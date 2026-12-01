#include "node.h"

#include <assert.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * The exam's node.c, with one change: every function checks the rules of the
 * problem, and writes down the first rule that was broken. tests.c shows it.
 * Don't change this file: on the exam you may change only graph_of_life.c.
 */

static pthread_mutex_t nodeLock = PTHREAD_MUTEX_INITIALIZER;   // for everything below

/* the graph, as in the exam's node.c */
static int num;
static bool* alive;
static int* num_neighbors;
static int** neighbors;

/* the checks, while a test runs SimulateGraphOfLife */
static bool checking;              // from CheckStart to CheckEnd
static int numIterations;
static char** expected;            // expected[t]: the nodes after t iterations, like "0110"
static bool printing;              // the first test prints what PrintAll prints
static int* changes;               // node -> its SetIsAlive calls so far
static int* changedBy;             // node -> the thread that calls SetIsAlive for it, 0: none yet
static int prints;                 // PrintAll calls so far
static bool returned;              // SimulateGraphOfLife returned
static int calls, callsAtReturn;   // every call: if it doesn't change, nothing is happening

typedef struct {
  int node;        // the node it calls SetIsAlive for, -1: none yet
  int changes;     // its SetIsAlive calls
  int firstRead;   // the first node it called IsAlive for, -1: none
} ThreadInfo;

static ThreadInfo* threads;        // threads[1..numThreads]: the threads that called a function here
static int numThreads, capThreads;
static int simulation;             // goes up in each CheckStart: the thread numbers start over
static int callerThread;           // the thread that calls SimulateGraphOfLife

static _Thread_local int mySimulation = 0, myNumber = 0;   // this thread's number in mySimulation

static char problem[300];          // the first rule that was broken, "" if none
#define LOG 8
static char events[LOG][100];      // the last LOG things that happened
static int numEvents;
static char eventsBeforeProblem[LOG][100];
static int numEventsBeforeProblem;

/* ---- the exam's functions for building a graph (main.c / tests.c call them) ---- */

void NodesInit(int num_nodes) {
  num = num_nodes;
  alive = calloc(num, sizeof(bool));
  assert(alive != NULL);
  num_neighbors = calloc(num, sizeof(int));
  assert(num_neighbors != NULL);
  neighbors = calloc(num, sizeof(int*));
  assert(neighbors != NULL);
}

void NodesDestroy() {
  free(alive);
  free(num_neighbors);
  for (int i = 0; i < num; i++) {
    free(neighbors[i]);
  }
  free(neighbors);
}

void SetNeighbors(int id, int k, int* n) {
  num_neighbors[id] = k;
  neighbors[id] = malloc(k * sizeof(int));
  assert(k == 0 || neighbors[id] != NULL);
  memcpy(neighbors[id], n, k * sizeof(int));
}

/* ---- under nodeLock ---- */

static void Problem(const char* format, ...) {
  if (problem[0] != '\0') return;   // only the first one
  va_list ap;
  va_start(ap, format);
  vsnprintf(problem, sizeof(problem), format, ap);
  va_end(ap);
  numEventsBeforeProblem = numEvents < LOG ? numEvents : LOG;
  for (int i = 0; i < numEventsBeforeProblem; i++) {
    strcpy(eventsBeforeProblem[i], events[(numEvents - numEventsBeforeProblem + i) % LOG]);
  }
}

/* show: print it in the first test too */
static void Event(bool show, const char* format, ...) {
  char* line = events[numEvents % LOG];
  va_list ap;
  va_start(ap, format);
  vsnprintf(line, 100, format, ap);
  va_end(ap);
  numEvents++;
  if (printing && show) printf("         %s\n", line);
}

/* the calling thread's number in this simulation: 1, 2, 3, ... */
static int Me(void) {
  if (mySimulation != simulation) {
    mySimulation = simulation;
    if (numThreads + 1 >= capThreads) {
      capThreads = capThreads * 2 + 16;
      threads = realloc(threads, capThreads * sizeof(ThreadInfo));
      assert(threads != NULL);
    }
    myNumber = ++numThreads;
    threads[myNumber] = (ThreadInfo){.node = -1, .changes = 0, .firstRead = -1};
  }
  return myNumber;
}

/* "node 3", or "a thread" if it hasn't called SetIsAlive yet: then we don't know its node */
static const char* Who(int me) {
  static char buf[30];
  if (threads[me].node >= 0) sprintf(buf, "node %d", threads[me].node);
  else strcpy(buf, "a thread");
  return buf;
}

static void State(char* buf) {
  for (int i = 0; i < num; i++) buf[i] = alive[i] ? '1' : '0';
  buf[num] = '\0';
}

#define NO_NODE (-1000000)   // PrintAll's id for Enter

/* every function starts with it (id: NO_NODE for PrintAll). false: there's no such node */
static bool Enter(const char* function, int id) {
  if (!checking) return true;
  calls++;
  if (returned) {
    if (id != NO_NODE) Problem("%s(%d) was called after SimulateGraphOfLife returned. It has to wait for every node's thread to finish", function, id);
    else Problem("%s was called after SimulateGraphOfLife returned. It has to wait for every node's thread to finish", function);
  }
  if (id != NO_NODE && (id < 0 || id >= num)) {
    Problem("%s(%d): there is no node %d. The nodes are 0..%d", function, id, id, num - 1);
    return false;
  }
  return true;
}

/* ---- the exam's functions ---- */

bool IsAlive(int id) {
  pthread_mutex_lock(&nodeLock);
  if (!Enter("IsAlive", id)) {
    pthread_mutex_unlock(&nodeLock);
    return false;
  }
  bool a = alive[id];
  if (checking) {
    int me = Me();
    if (threads[me].firstRead < 0) threads[me].firstRead = id;
    // the iteration this thread counts for: the one after its node's last change. If it
    // hasn't changed a node yet, the one after the slowest node's last change
    int it = threads[me].changes + 1;
    if (threads[me].node < 0) {
      int slowest = numIterations;
      for (int i = 0; i < num; i++) {
        if (changes[i] < slowest) slowest = changes[i];
      }
      it = slowest + 1;
    }
    if (me == callerThread) {
      Problem("IsAlive(%d) was called in SimulateGraphOfLife's own thread. Each node counts its alive neighbors in its own thread", id);
    } else if (changes[id] >= it) {
      Problem("%s read node %d while counting for iteration %d, but node %d had already changed for iteration %d. "
              "The count needs the states from the start of the iteration: nobody may change before everybody has counted",
              Who(me), id, it, id, it);
    } else if (changes[id] < it - 1) {
      Problem("%s started counting for iteration %d, but node %d hasn't changed for iteration %d yet. "
              "Every node has to finish iteration %d first",
              Who(me), it, id, it - 1, it - 1);
    }
  }
  pthread_mutex_unlock(&nodeLock);
  return a;
}

void SetIsAlive(int id, bool a) {
  pthread_mutex_lock(&nodeLock);
  if (!Enter("SetIsAlive", id)) {
    pthread_mutex_unlock(&nodeLock);
    return;
  }
  if (checking) {
    int me = Me();
    int it = changes[id] + 1;   // the iteration it changes for
    if (me == callerThread) {
      Problem("SetIsAlive(%d) was called in SimulateGraphOfLife's own thread. Each node needs a thread of its own", id);
    } else if (threads[me].node >= 0 && threads[me].node != id) {
      Problem("the thread of node %d also called SetIsAlive(%d). Each node needs a thread of its own", threads[me].node, id);
    } else if (changedBy[id] != 0 && changedBy[id] != me) {
      Problem("SetIsAlive(%d) was called by two different threads. Each node needs one thread, for all the iterations", id);
    } else if (it > numIterations) {
      Problem("SetIsAlive(%d) was called %d times, but there are only %d iterations", id, it, numIterations);
    } else if (prints < it - 1) {
      Problem("node %d changed for iteration %d before PrintAll was called for iteration %d", id, it, it - 1);
    } else {
      int count = 0;
      for (int i = 0; i < num_neighbors[id]; i++) count += expected[it - 1][neighbors[id][i]] == '1';
      bool should = expected[it][id] == '1';
      if (a != should) {
        Problem("SetIsAlive(%d, %s) in iteration %d, but node %d had %d alive neighbors at the start of it, so it should be %s",
                id, a ? "true" : "false", it, id, count, should ? "alive (true)" : "dead (false)");
      }
    }
    if (threads[me].node < 0) threads[me].node = id;
    if (changedBy[id] == 0) changedBy[id] = me;
    threads[me].changes++;
    changes[id]++;
    Event(false, "node %d changed for iteration %d: %s", id, it, a ? "alive" : "dead");
  }
  alive[id] = a;
  pthread_mutex_unlock(&nodeLock);
}

int GetNumNeighbors(int id) {
  pthread_mutex_lock(&nodeLock);
  int k = Enter("GetNumNeighbors", id) ? num_neighbors[id] : 0;
  pthread_mutex_unlock(&nodeLock);
  return k;
}

int* GetNeighbors(int id) {
  pthread_mutex_lock(&nodeLock);
  int* n = Enter("GetNeighbors", id) ? neighbors[id] : NULL;
  pthread_mutex_unlock(&nodeLock);
  return n;
}

void PrintAll() {
  pthread_mutex_lock(&nodeLock);
  char state[num + 1];
  State(state);
  if (!checking) {
    printf("%s\n", state);
    pthread_mutex_unlock(&nodeLock);
    return;
  }
  Enter("PrintAll", NO_NODE);
  int p = prints + 1;   // the iteration it prints
  int behind = -1, ahead = -1;
  for (int i = 0; i < num; i++) {
    if (changes[i] < p && behind < 0) behind = i;
    if (changes[i] > p && ahead < 0) ahead = i;
  }
  bool nobody = true;   // nobody changed since the last PrintAll
  for (int i = 0; i < num; i++) nobody = nobody && changes[i] == p - 1;
  if (p > numIterations) {
    Problem("PrintAll was called %d times, but there are only %d iterations", p, numIterations);
  } else if (nobody && p == 1) {
    Problem("PrintAll was called before any node changed for iteration 1. It has to be called after every node changed");
  } else if (nobody) {
    Problem("PrintAll was called again before any node changed for iteration %d. It has to be called once per iteration", p);
  } else if (behind >= 0) {
    Problem("PrintAll for iteration %d was called before node %d changed for iteration %d", p, behind, p);
  } else if (ahead >= 0) {
    Problem("PrintAll for iteration %d was called after node %d had already changed for iteration %d", p, ahead, p + 1);
  } else if (strcmp(state, expected[p]) != 0) {
    Problem("after iteration %d the nodes are %s, but they should be %s", p, state, expected[p]);
  }
  prints++;
  Event(true, "after iteration %d: %s", p, state);
  pthread_mutex_unlock(&nodeLock);
}

/* ---- for tests.c ---- */

/* in the thread that then calls SimulateGraphOfLife: forget the last simulation */
void CheckStart(int num_iterations, char** expected_states, bool print) {
  pthread_mutex_lock(&nodeLock);
  checking = true;
  numIterations = num_iterations;
  expected = expected_states;
  printing = print;
  free(changes);
  free(changedBy);
  changes = calloc(num, sizeof(int));
  changedBy = calloc(num, sizeof(int));
  prints = 0;
  returned = false;
  calls = callsAtReturn = 0;
  simulation++;
  numThreads = 0;
  callerThread = Me();
  problem[0] = '\0';
  numEvents = 0;
  pthread_mutex_unlock(&nodeLock);
}

/* right after SimulateGraphOfLife returned: is everything done? */
void CheckReturned(void) {
  pthread_mutex_lock(&nodeLock);
  returned = true;
  callsAtReturn = calls;
  int behind = -1, total = 0;
  for (int i = 0; i < num; i++) {
    total += changes[i];
    if (changes[i] < numIterations && behind < 0) behind = i;
  }
  int reader = -1;   // a thread that read but never changed a node
  for (int t = 1; t <= numThreads; t++) {
    if (t != callerThread && threads[t].firstRead >= 0 && threads[t].node < 0 && reader < 0) reader = t;
  }
  if (total == 0 && numIterations > 0) {
    Problem("SimulateGraphOfLife returned before any node changed (SetIsAlive wasn't called)");
  } else if (behind >= 0) {
    Problem("SimulateGraphOfLife returned, but node %d changed only %d times in %d iterations. "
            "It has to wait for every node's thread to finish", behind, changes[behind], numIterations);
  } else if (prints != numIterations) {
    Problem("SimulateGraphOfLife returned, but PrintAll was called %d times in %d iterations. It has to be called once per iteration",
            prints, numIterations);
  } else if (reader >= 0) {
    Problem("IsAlive(%d) was called by a thread that never called SetIsAlive. Each node counts its alive neighbors in its own thread",
            threads[reader].firstRead);
  } else {
    char state[num + 1];
    State(state);
    if (strcmp(state, expected[numIterations]) != 0) {
      Problem("after %d iterations the nodes are %s, but they should be %s", numIterations, state, expected[numIterations]);
    }
  }
  pthread_mutex_unlock(&nodeLock);
}

/* the test is over: the functions don't check anymore */
void CheckEnd(void) {
  pthread_mutex_lock(&nodeLock);
  checking = false;
  pthread_mutex_unlock(&nodeLock);
}

/* how many calls so far: if it doesn't change, nobody is doing anything */
int CheckCalls(void) {
  pthread_mutex_lock(&nodeLock);
  int c = calls;
  pthread_mutex_unlock(&nodeLock);
  return c;
}

/* was anything called after SimulateGraphOfLife returned? */
bool CheckCalledAfterReturn(void) {
  pthread_mutex_lock(&nodeLock);
  bool after = returned && calls != callsAtReturn;
  pthread_mutex_unlock(&nodeLock);
  return after;
}

/* the first rule that was broken: "" if none (copied into buf) */
void CheckProblem(char* buf) {
  pthread_mutex_lock(&nodeLock);
  strcpy(buf, problem);
  pthread_mutex_unlock(&nodeLock);
}

/* prints the nodes by how many times they changed */
static void ShowNodes(int c) {
  int count = 0;
  for (int i = 0; i < num; i++) count += changes[i] == c;
  if (count == 0) return;
  printf("           %s %d time%s:", count == 1 ? "1 node changed" : "nodes that changed", c, c == 1 ? "" : "s");
  int shown = 0;
  for (int i = 0; i < num && shown < 10; i++) {
    if (changes[i] == c) {
      printf(" %d", i);
      shown++;
    }
  }
  printf(count > 10 ? " ... (%d nodes)\n" : "\n", count);
}

/* where the simulation is stuck */
void CheckShowStuck(void) {
  pthread_mutex_lock(&nodeLock);
  int lo = numIterations, hi = 0;
  for (int i = 0; i < num; i++) {
    if (changes[i] < lo) lo = changes[i];
    if (changes[i] > hi) hi = changes[i];
  }
  if (num > 0 && lo == hi) {
    printf("           every node changed %d time%s (%d iterations)\n", lo, lo == 1 ? "" : "s", numIterations);
  } else {
    for (int c = lo; c <= hi; c++) ShowNodes(c);
  }
  printf("           PrintAll was called %d time%s\n", prints, prints == 1 ? "" : "s");
  printf("           threads that called IsAlive or SetIsAlive: %d (%d nodes)\n", numThreads - 1, num);
  pthread_mutex_unlock(&nodeLock);
}

/* prints what happened just before the first broken rule */
void CheckShowEventsBeforeProblem(void) {
  pthread_mutex_lock(&nodeLock);
  if (numEventsBeforeProblem > 0) printf("         what happened just before:\n");
  for (int i = 0; i < numEventsBeforeProblem; i++) printf("           %s\n", eventsBeforeProblem[i]);
  pthread_mutex_unlock(&nodeLock);
}
