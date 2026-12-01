#include "graph_of_life.h"
#include "node.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*
 * Each test builds a graph, calls SimulateGraphOfLife(num_nodes, num_iterations)
 * in a thread of its own and waits for it to return. node.c checks every call
 * of IsAlive, SetIsAlive and PrintAll against the rules:
 *   - each node has a thread of its own, the same one in every iteration, and
 *     that thread counts the node's alive neighbors and calls SetIsAlive for it;
 *   - a node counts with the states from the start of the iteration: nobody
 *     changes before everybody has counted, and nobody counts for the next
 *     iteration before everybody has changed;
 *   - a node is alive after an iteration if it had 2 or 3 alive neighbors;
 *   - PrintAll is called exactly once per iteration, after every node changed
 *     and before any node changes again;
 *   - SimulateGraphOfLife returns after every node's thread is done.
 * A test that breaks a rule shows the first broken rule and what happened just
 * before it. The first test prints what PrintAll prints, like the exam's main.c.
 *
 * If nothing happens for 2 seconds the test says "hangs" and shows how far the
 * nodes got. Then the next tests are skipped: the threads that are stuck would
 * mix with the next test's.
 */

/* in node.c */
void NodesInit(int num_nodes);
void NodesDestroy();
void SetNeighbors(int id, int k, int* n);
void CheckStart(int num_iterations, char** expected_states, bool print);
void CheckReturned(void);
void CheckEnd(void);
int CheckCalls(void);
bool CheckCalledAfterReturn(void);
void CheckProblem(char* buf);
void CheckShowStuck(void);
void CheckShowEventsBeforeProblem(void);

static pthread_mutex_t testLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t testCond = PTHREAD_COND_INITIALIZER;
static int passed = 0, total = 0;
static bool stopped = false;   // a simulation didn't finish: the next tests are skipped
static unsigned seed = 1;

/* ---- helpers ---- */

static double Now(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void Pause(int ms) {
  struct timespec ts = {ms / 1000, (ms % 1000) * 1000000L};
  nanosleep(&ts, NULL);
}

static int Random(int n) {
  seed = seed * 1103515245 + 12345;
  return (seed >> 16) % n;
}

/* ---- graphs ---- */

typedef struct {
  int n;
  int* degree;
  int** neighbor;   // neighbor[i][0..degree[i]-1]
  char* start;      // "1001": alive at the start
} Graph;

static Graph* NewGraph(int n) {
  Graph* g = calloc(1, sizeof(Graph));
  g->n = n;
  g->degree = calloc(n, sizeof(int));
  g->neighbor = calloc(n, sizeof(int*));
  for (int i = 0; i < n; i++) g->neighbor[i] = calloc(n, sizeof(int));
  g->start = calloc(n + 1, 1);
  memset(g->start, '0', n);
  return g;
}

static void FreeGraph(Graph* g) {
  for (int i = 0; i < g->n; i++) free(g->neighbor[i]);
  free(g->neighbor);
  free(g->degree);
  free(g->start);
  free(g);
}

static bool Connected(Graph* g, int a, int b) {
  for (int i = 0; i < g->degree[a]; i++) {
    if (g->neighbor[a][i] == b) return true;
  }
  return false;
}

static void Edge(Graph* g, int a, int b) {
  if (a == b || Connected(g, a, b)) return;
  g->neighbor[a][g->degree[a]++] = b;
  g->neighbor[b][g->degree[b]++] = a;
}

/* n nodes, each one connected to about `edges` others at random; about half alive */
static Graph* RandomGraph(int n, int edges, unsigned s) {
  seed = s;
  Graph* g = NewGraph(n);
  for (int i = 0; i < n; i++) {
    for (int e = 0; e < edges && n > 1; e++) Edge(g, i, Random(n));
    g->start[i] = Random(2) ? '1' : '0';
  }
  return g;
}

/* states[t]: the nodes after t iterations, computed one node at a time */
static char** Expected(Graph* g, int iterations) {
  char** states = malloc((iterations + 1) * sizeof(char*));
  states[0] = strdup(g->start);
  for (int t = 1; t <= iterations; t++) {
    states[t] = strdup(states[t - 1]);
    for (int i = 0; i < g->n; i++) {
      int count = 0;
      for (int k = 0; k < g->degree[i]; k++) count += states[t - 1][g->neighbor[i][k]] == '1';
      states[t][i] = count == 2 || count == 3 ? '1' : '0';
    }
  }
  return states;
}

static void FreeExpected(char** states, int iterations) {
  for (int t = 0; t <= iterations; t++) free(states[t]);
  free(states);
}

/* gives the graph to node.c, like the exam's main.c */
static void Install(Graph* g) {
  NodesInit(g->n);
  for (int i = 0; i < g->n; i++) {
    SetNeighbors(i, g->degree[i], g->neighbor[i]);
    SetIsAlive(i, g->start[i] == '1');
  }
}

/* ---- one simulation ---- */

typedef struct {
  int n, iterations;
  bool print;
  char** expected;
  bool returned;   // SimulateGraphOfLife returned. Under testLock
  bool mayExit;    // the test is over. Under testLock
} Run;

/* SimulateGraphOfLife may give its threads pointers into its stack (&args[i],
   &barrier). If it returns before they're done, they still use them. So it's
   called below 64 KB of stack that nothing uses: the calls after it returns
   don't reach its stack, and its threads don't crash */
static void CallSimulate(Run* run) {
  volatile char unused[64 * 1024];
  unused[0] = 0;
  SimulateGraphOfLife(run->n, run->iterations);
  unused[1] = unused[0];
}

static void* RunSimulation(void* a) {
  Run* run = a;
  CheckStart(run->iterations, run->expected, run->print);
  CallSimulate(run);
  CheckReturned();
  pthread_mutex_lock(&testLock);
  run->returned = true;
  pthread_cond_broadcast(&testCond);
  // and this thread, with SimulateGraphOfLife's stack, stays until the test is over
  while (!run->mayExit) pthread_cond_wait(&testCond, &testLock);
  pthread_mutex_unlock(&testLock);
  free(run);
  return NULL;
}

typedef struct {
  bool returned;      // SimulateGraphOfLife returned
  bool hangs;         // it didn't, and nothing happened for 2 seconds
  bool tooSlow;       // it didn't return in 30 seconds, but things were still happening
  bool callsAfter;    // something was called after it returned: its threads may still run
  char problem[300];  // the first broken rule, "" if none
} Outcome;

/* has the number of calls changed in the last ms milliseconds? */
static bool StillGoing(int ms) {
  int before = CheckCalls();
  Pause(ms);
  return CheckCalls() != before;
}

/* grace: after SimulateGraphOfLife returned, waits 20 ms more to see whether
   its threads still call something */
static Outcome Simulate(Graph* g, int iterations, bool print, bool grace) {
  Install(g);
  Run* run = calloc(1, sizeof(Run));
  run->n = g->n;
  run->iterations = iterations;
  run->print = print;
  run->expected = Expected(g, iterations);
  char** expected = run->expected;
  pthread_t thread;
  pthread_create(&thread, NULL, RunSimulation, run);
  pthread_detach(thread);   // nobody joins it: Simulate waits for run->returned

  Outcome o = {0};
  double start = Now(), lastCall = start;
  int calls = -1;
  pthread_mutex_lock(&testLock);
  while (!run->returned) {
    int c = CheckCalls();
    if (c != calls) {
      calls = c;
      lastCall = Now();
    }
    if (Now() - lastCall > 2) {
      o.hangs = true;
      break;
    }
    if (Now() - start > 30) {
      o.tooSlow = true;
      break;
    }
    struct timespec until;   // wake up in 50 ms, or when it returns
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_nsec += 50 * 1000000L;
    if (until.tv_nsec >= 1000000000L) {
      until.tv_sec++;
      until.tv_nsec -= 1000000000L;
    }
    pthread_cond_timedwait(&testCond, &testLock, &until);
  }
  o.returned = run->returned;
  pthread_mutex_unlock(&testLock);
  if (o.returned) {
    if (grace) Pause(20);   // is anything called after SimulateGraphOfLife returned?
    o.callsAfter = CheckCalledAfterReturn();
    for (int i = 0; i < 10 && o.callsAfter && StillGoing(200); i++) {
    }
  }
  CheckProblem(o.problem);
  if (o.returned && !o.callsAfter) {   // else its threads may still use the nodes and its stack
    CheckEnd();
    pthread_mutex_lock(&testLock);
    run->mayExit = true;
    pthread_cond_broadcast(&testCond);
    pthread_mutex_unlock(&testLock);
    NodesDestroy();
    FreeExpected(expected, iterations);
  }
  return o;
}

static bool Ok(Outcome* o) {
  return o->returned && !o->callsAfter && o->problem[0] == '\0';
}

/* the lines under [FAIL] */
static void ShowWhy(Outcome* o) {
  if (o->problem[0] != '\0') {
    printf("         %s\n", o->problem);
    CheckShowEventsBeforeProblem();
  }
  if (o->hangs) {
    printf("         %s: SimulateGraphOfLife didn't return, and nothing has happened for 2 seconds:\n",
           o->problem[0] != '\0' ? "then it hangs" : "hangs");
    CheckShowStuck();
  } else if (o->tooSlow) {
    printf("         too slow: SimulateGraphOfLife didn't return in 30 seconds\n");
    CheckShowStuck();
  }
  if (o->callsAfter) {
    printf("         After SimulateGraphOfLife returned, its threads still called IsAlive, SetIsAlive or\n"
           "         PrintAll: it has to wait for them (pthread_join).\n");
  }
  if (!o->returned || o->callsAfter) {
    printf("         The next tests are skipped: this simulation's threads aren't done, and they would\n"
           "         mix with the next one's.\n");
    stopped = true;
  }
}

static bool Start(const char* name, bool print) {
  total++;
  if (stopped) {
    printf("  [SKIP] %s\n", name);
    return false;
  }
  printf(print ? "  [ .. ] %s\n" : "  [ .. ] %s", name);
  fflush(stdout);   // if it hangs, its name is already on the screen
  return true;
}

static void Result(const char* name, bool print, bool ok) {
  if (print) printf("  [%s] %s\n", ok ? " OK " : "FAIL", name);
  else printf("\r  [%s]\n", ok ? " OK " : "FAIL");
  if (ok) passed++;
}

/* ---- the tests ---- */

/* frees the graph */
static void Test(const char* name, Graph* g, int iterations, bool print) {
  if (!Start(name, print)) {
    FreeGraph(g);
    return;
  }
  if (print) {
    printf("         edges:");
    for (int i = 0; i < g->n; i++) {
      for (int k = 0; k < g->degree[i]; k++) {
        if (i < g->neighbor[i][k]) printf(" %d-%d", i, g->neighbor[i][k]);
      }
    }
    printf("\n         at the start: %s\n", g->start);
  }
  Outcome o = Simulate(g, iterations, print, true);
  Result(name, print, Ok(&o));
  if (!Ok(&o)) ShowWhy(&o);
  FreeGraph(g);
}

/* the exam's main.c: 4 nodes in a circle, 0 and 3 alive */
static Graph* Example(void) {
  Graph* g = NewGraph(4);
  Edge(g, 0, 1);
  Edge(g, 0, 2);
  Edge(g, 1, 3);
  Edge(g, 2, 3);
  strcpy(g->start, "1001");
  return g;
}

/* one node, alive, without neighbors */
static Graph* Alone(void) {
  Graph* g = NewGraph(1);
  g->start[0] = '1';
  return g;
}

/* n nodes in a circle (n even), every other one alive: in each iteration the
   alive ones die and the dead ones come alive */
static Graph* Circle(int n) {
  Graph* g = NewGraph(n);
  for (int i = 0; i < n; i++) {
    Edge(g, i, (i + 1) % n);
    g->start[i] = i % 2 == 0 ? '1' : '0';
  }
  return g;
}

/* many small graphs, one after another */
static void TestMany(const char* name, int graphs) {
  if (!Start(name, false)) return;
  for (int i = 0; i < graphs; i++) {
    int n = 1 + i % 8, iterations = 1 + i % 5;
    Graph* g = RandomGraph(n, 2, 9000 + i);
    Outcome o = Simulate(g, iterations, false, false);
    FreeGraph(g);
    if (!Ok(&o)) {
      Result(name, false, false);
      printf("         simulation %d of %d (%d node%s, %d iteration%s):\n", i + 1, graphs, n, n == 1 ? "" : "s",
             iterations, iterations == 1 ? "" : "s");
      ShowWhy(&o);
      return;
    }
  }
  Result(name, false, true);
}

int main(void) {
  printf("Graph of life\n");
  Test("the exam's example: 4 nodes in a circle, 10 iterations", Example(), 10, true);
  Test("1 node without neighbors, 3 iterations: it dies", Alone(), 3, false);
  Test("10 nodes in a circle, every other one alive, 20 iterations", Circle(10), 20, false);
  Test("100 nodes, random neighbors, 20 iterations", RandomGraph(100, 3, 100), 20, false);
  Test("500 nodes, 5 iterations", RandomGraph(500, 3, 500), 5, false);
  Test("20 nodes in a circle, 1000 iterations", Circle(20), 1000, false);
  TestMany("100 small graphs in a row", 100);
  Test("0 iterations: nothing changes and nothing is printed", RandomGraph(5, 2, 5), 0, false);
  printf("%d / %d tests passed\n", passed, total);
  return 0;
}
