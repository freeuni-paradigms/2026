#include "transform.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef COUNT_THREADS
#undef pthread_create   // tests.c makes its own threads with the real one
#endif

/*
 * Each test calls Transform(heights, n) in a thread of its own, waits for it
 * and checks:
 *   - that it returns the number of stages, computed here one tree at a time;
 *   - that it created exactly n threads, one per tree, for all the stages;
 *   - that none of its threads is still running when it returns.
 * The thread checks need make: it compiles transform.c with count_threads.h,
 * so every pthread_create of transform.c comes here first.
 *
 * If Transform doesn't return in 5 seconds the test says "hangs", and the next
 * tests are skipped: the threads that are stuck would mix with the next test's.
 */

#define LIMIT 5   // seconds

static pthread_mutex_t testLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t testCond = PTHREAD_COND_INITIALIZER;
static bool counted = false;   // compiled with count_threads.h
static int passed = 0, total = 0;
static bool stopped = false;   // a Transform didn't finish: the next tests are skipped
static unsigned seed = 1;

/* ---- one Transform ---- */

typedef struct {
  int* heights;   // a copy: Transform may change it
  int n;
  int result;
  bool returned;        // Transform returned. Under testLock
  int created;          // threads that transform.c created for it. Under testLock
  int running;          // of them, the ones that haven't finished. Under testLock
  int runningAtReturn;  // the same, when Transform returned. Under testLock
  bool mayExit;         // the test is over. Under testLock
} Run;

static _Thread_local Run* currentRun = NULL;   // the Transform this thread works for

/* ---- counting transform.c's threads ---- */

#ifdef COUNT_THREADS
typedef struct {
  void* (*start)(void*);
  void* arg;
  Run* run;
} StartArgs;

static void Finished(void* data) {
  Run* run = data;
  pthread_mutex_lock(&testLock);
  run->running--;
  pthread_cond_broadcast(&testCond);
  pthread_mutex_unlock(&testLock);
}

static void* Counted(void* data) {
  StartArgs s = *(StartArgs*)data;
  free(data);
  currentRun = s.run;   // the threads it creates count for the same Transform
  void* result;
  pthread_cleanup_push(Finished, s.run);   // also if the thread calls pthread_exit
  result = s.start(s.arg);
  pthread_cleanup_pop(1);
  return result;
}

int CountedCreate(pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg) {
  Run* run = currentRun;
  StartArgs* s = malloc(sizeof(StartArgs));
  s->start = start;
  s->arg = arg;
  s->run = run;
  pthread_mutex_lock(&testLock);
  run->created++;
  run->running++;
  pthread_mutex_unlock(&testLock);
  int err = pthread_create(thread, attr, Counted, s);
  if (err != 0) {
    pthread_mutex_lock(&testLock);
    run->created--;
    run->running--;
    pthread_mutex_unlock(&testLock);
    free(s);
  }
  return err;
}
#endif

/* ---- helpers ---- */

static double Now(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* waits on testCond (testLock held) for at most ms milliseconds */
static void WaitTest(int ms) {
  struct timespec until;
  clock_gettime(CLOCK_REALTIME, &until);
  until.tv_nsec += ms * 1000000L;
  while (until.tv_nsec >= 1000000000L) {
    until.tv_sec++;
    until.tv_nsec -= 1000000000L;
  }
  pthread_cond_timedwait(&testCond, &testLock, &until);
}

static int Random(int n) {
  seed = seed * 1103515245 + 12345;
  return (seed >> 16) % n;
}

/* the answer, one tree at a time */
static int Expected(const int* start, int n) {
  int* h = malloc(n * sizeof(int));
  int* next = malloc(n * sizeof(int));
  memcpy(h, start, n * sizeof(int));
  int stages = 0;
  while (true) {
    bool grew = false;
    for (int i = 0; i < n; i++) {
      next[i] = h[i];
      if (i > 0 && h[i - 1] > next[i]) next[i] = h[i - 1];
      if (i < n - 1 && h[i + 1] > next[i]) next[i] = h[i + 1];
      if (next[i] != h[i]) grew = true;
    }
    if (!grew) break;
    stages++;
    int* t = h;
    h = next;
    next = t;
  }
  free(h);
  free(next);
  return stages;
}

/* the lines under [FAIL] */
static char why[4000];

static void Why(const char* format, ...) {
  size_t len = strlen(why);
  va_list args;
  va_start(args, format);
  vsnprintf(why + len, sizeof(why) - len, format, args);
  va_end(args);
}

static void WhyHeights(const int* h, int n) {
  if (n > 12) {
    Why("%d trees", n);
    return;
  }
  for (int i = 0; i < n; i++) Why(i == 0 ? "%d" : " %d", h[i]);
}

/* Transform may give its threads pointers into its stack. If it returns before
   they're done, they still use them. So it's called below 64 KB of stack that
   nothing uses: the calls after it returns don't reach its stack */
static int CallTransform(Run* run) {
  volatile char unused[64 * 1024];
  unused[0] = 0;
  int result = Transform(run->heights, run->n);
  unused[1] = unused[0];
  return result;
}

static void* RunTransform(void* a) {
  Run* run = a;
  currentRun = run;
  int result = CallTransform(run);
  pthread_mutex_lock(&testLock);
  run->result = result;
  run->returned = true;
  run->runningAtReturn = run->running;
  pthread_cond_broadcast(&testCond);
  // and this thread, with Transform's stack, stays until the test is over
  while (!run->mayExit) pthread_cond_wait(&testCond, &testLock);
  pthread_mutex_unlock(&testLock);
  free(run->heights);
  free(run);
  return NULL;
}

static Run* StartTransform(const int* heights, int n) {
  Run* run = calloc(1, sizeof(Run));
  run->heights = malloc(n * sizeof(int));
  memcpy(run->heights, heights, n * sizeof(int));
  run->n = n;
  pthread_t thread;
  pthread_create(&thread, NULL, RunTransform, run);
  pthread_detach(thread);   // nobody joins it: we wait for run->returned
  return run;
}

/* waits until the runs returned, LIMIT seconds at most. Under testLock */
static bool WaitReturned(Run** runs, int k) {
  double start = Now();
  while (true) {
    bool all = true;
    for (int i = 0; i < k; i++) all = all && runs[i]->returned;
    if (all) return true;
    if (Now() - start > LIMIT) return false;
    WaitTest(50);
  }
}

/* runs the Transforms (at the same time if k > 1) and checks them. Writes why
   into `why` if something is wrong */
static bool Check(int** heights, int* n, int k) {
  int expected[k];
  for (int i = 0; i < k; i++) expected[i] = Expected(heights[i], n[i]);
  Run* runs[k];
  for (int i = 0; i < k; i++) runs[i] = StartTransform(heights[i], n[i]);

  pthread_mutex_lock(&testLock);
  bool returned = WaitReturned(runs, k);
  pthread_mutex_unlock(&testLock);

  bool ok = returned;
  for (int i = 0; i < k; i++) {
    pthread_mutex_lock(&testLock);
    Run run = *runs[i];   // a copy, to read it without the lock
    pthread_mutex_unlock(&testLock);
    if (k > 1) Why("         Transform %d:\n", i + 1);
    if (!run.returned) {
      Why("         hangs: Transform didn't return in %d seconds", LIMIT);
      if (counted) Why(" (%d of its %d threads haven't finished)", run.running, run.created);
      Why("\n");
      continue;
    }
    if (run.result != expected[i]) {
      ok = false;
      Why("         ");
      WhyHeights(heights[i], n[i]);
      Why(": expected %d, got %d\n", expected[i], run.result);
    }
    if (counted && run.created != n[i]) {
      ok = false;
      Why("         Transform created %d threads for %d trees. It needs one thread per tree,\n"
          "         for all the stages.\n", run.created, n[i]);
    }
    if (counted && run.runningAtReturn > 0) {
      ok = false;
      Why("         When Transform returned, %d of its threads hadn't finished: it has to wait\n"
          "         for them (pthread_join).\n", run.runningAtReturn);
    }
  }
  if (ok) why[0] = '\0';   // no "Transform 1:" lines when nothing is wrong

  // its threads have to be done before the next test: they may use Transform's stack
  pthread_mutex_lock(&testLock);
  double start = Now();
  bool done = false;
  while (returned && !done) {
    done = true;
    for (int i = 0; i < k; i++) done = done && runs[i]->running == 0;
    if (done || Now() - start > 2) break;
    WaitTest(50);
  }
  if (done) {
    for (int i = 0; i < k; i++) runs[i]->mayExit = true;
    pthread_cond_broadcast(&testCond);
  }
  pthread_mutex_unlock(&testLock);
  if (!done) {
    Why("         The next tests are skipped: this Transform's threads aren't done, and they would\n"
        "         mix with the next one's.\n");
    stopped = true;
  }
  return ok;
}

/* ---- the tests ---- */

static bool Start(const char* name) {
  total++;
  why[0] = '\0';
  if (stopped) {
    printf("  [SKIP] %s\n", name);
    return false;
  }
  printf("  [ .. ] %s", name);
  fflush(stdout);   // if it hangs, its name is already on the screen
  return true;
}

static void Result(const char* name, bool ok) {
  printf("\r  [%s] %s\n%s", ok ? " OK " : "FAIL", name, why);
  if (ok) passed++;
}

/* Transform(heights, n) once */
static void Test(const char* name, int* heights, int n) {
  if (!Start(name)) return;
  Result(name, Check(&heights, &n, 1));
}

/* n trees going up: 0 1 2 ... (or down) */
static int* Line(int n, bool up) {
  int* h = malloc(n * sizeof(int));
  for (int i = 0; i < n; i++) h[i] = up ? i : n - 1 - i;
  return h;
}

/* n random heights between -max and max */
static int* RandomHeights(int n, int max) {
  int* h = malloc(n * sizeof(int));
  for (int i = 0; i < n; i++) h[i] = Random(2 * max + 1) - max;
  return h;
}

/* many small forests, one after another */
static void TestMany(const char* name, int forests) {
  if (!Start(name)) return;
  seed = 300;
  for (int i = 0; i < forests; i++) {
    int n = 1 + Random(20);
    int* h = RandomHeights(n, 20);
    bool ok = Check(&h, &n, 1);
    free(h);
    if (!ok) {
      char line[100];
      snprintf(line, sizeof(line), "         forest %d of %d:\n", i + 1, forests);
      memmove(why + strlen(line), why, strlen(why) + 1);
      memcpy(why, line, strlen(line));
      Result(name, false);
      return;
    }
  }
  Result(name, true);
}

/* two Transforms at the same time */
static void TestTwo(const char* name) {
  if (!Start(name)) return;
  int* h[2] = {Line(50, true), Line(60, false)};
  int n[2] = {50, 60};
  Result(name, Check(h, n, 2));
  free(h[0]);
  free(h[1]);
}

int main(void) {
  printf("Transform\n");
#ifdef COUNT_THREADS
  counted = true;
#else
  printf("(the threads aren't counted: compile with make)\n");
#endif
  int example[] = {1, 2, 3};
  Test("the statement's example: 1 2 3", example, 3);
  int allEqual[] = {2, 2, 2};
  Test("the exam's AllEqual: 2 2 2", allEqual, 3);
  int one[] = {2, 1, 2};
  Test("the exam's One: 2 1 2", one, 3);
  int two[] = {0, 1, 2};
  Test("the exam's Two: 0 1 2", two, 3);
  int many[] = {5, 3, 2, 5, 8, 10, 1};
  Test("the exam's Many: 5 3 2 5 8 10 1", many, 7);
  int single[] = {7};
  Test("1 tree", single, 1);
  int pair[] = {5, 1};
  Test("2 trees: 5 1", pair, 2);
  int negative[] = {-5, -1, -3};
  Test("negative heights: -5 -1 -3", negative, 3);
  int* up = Line(100, true);
  Test("100 trees going up: 0 1 2 ... 99", up, 100);
  free(up);
  int middle[101];
  for (int i = 0; i < 101; i++) middle[i] = i <= 50 ? i : 100 - i;
  Test("101 trees, the tallest in the middle", middle, 101);
  seed = 1000;
  int* big = RandomHeights(200, 1000000);
  Test("200 trees, random heights", big, 200);
  free(big);
  TestMany("300 small forests in a row (1-20 trees, random heights)", 300);
  TestTwo("two Transforms at the same time (50 and 60 trees)");
  printf("%d / %d tests passed\n", passed, total);
  return 0;
}
