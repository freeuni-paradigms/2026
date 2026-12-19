#include "hashset.h"
#include "vector.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include "gl/lunit/lunit.h"

typedef struct {
  int key;
  int value;
} Entry;

typedef struct {
  unsigned char bytes[7];
} Blob;

typedef struct {
  unsigned char key;
  unsigned char payload[6];
} OddRecord;

typedef struct {
  int key;
  int serial;
  char* payload;
} Owned;

typedef struct {
  int count;
  int values[16];
  int increment;
} VectorMapState;

typedef struct {
  int count;
  int duplicate;
  int out_of_range;
  int seen[300];
  long sum;
  int increment;
} HashMapState;

typedef struct {
  int count;
  long sum;
} LargeMapState;

static int comparison_calls;
static int free_calls;
static int freed_serials[512];
static int last_hash_num_buckets;
static int null_aux_calls;
static int null_aux_was_nonnull;

static int IntCompare(const void* first, const void* second) {
  const int a = *(const int*)first;
  const int b = *(const int*)second;
  return (a > b) - (a < b);
}

static int CountingIntCompare(const void* first, const void* second) {
  ++comparison_calls;
  return IntCompare(first, second);
}

static int EntryCompare(const void* first, const void* second) {
  const Entry* a = first;
  const Entry* b = second;
  return (a->key > b->key) - (a->key < b->key);
}

static int EntryHash(const void* element, int numBuckets) {
  const Entry* entry = element;
  return entry->key % numBuckets;
}

static int ConstantEntryHash(const void* element, int numBuckets) {
  (void)element;
  (void)numBuckets;
  return 0;
}

static int OddRecordCompare(const void* first, const void* second) {
  const OddRecord* a = first;
  const OddRecord* b = second;
  return (a->key > b->key) - (a->key < b->key);
}

static int OddRecordHash(const void* element, int numBuckets) {
  const OddRecord* record = element;
  return record->key % numBuckets;
}

static int SpyEntryHash(const void* element, int numBuckets) {
  const Entry* entry = element;
  last_hash_num_buckets = numBuckets;
  return entry->key % numBuckets;
}

static int OwnedCompare(const void* first, const void* second) {
  const Owned* a = first;
  const Owned* b = second;
  return (a->key > b->key) - (a->key < b->key);
}

static int OwnedHash(const void* element, int numBuckets) {
  const Owned* owned = element;
  return owned->key % numBuckets;
}

static char* CopyString(const char* source) {
  const size_t size = strlen(source) + 1;
  char* copy = malloc(size);
  if (copy != NULL) {
    memcpy(copy, source, size);
  }
  return copy;
}

static Owned MakeOwned(int key, int serial, const char* payload) {
  Owned owned;
  owned.key = key;
  owned.serial = serial;
  owned.payload = CopyString(payload);
  return owned;
}

static void ResetFreeTracking(void) {
  free_calls = 0;
  memset(freed_serials, 0, sizeof(freed_serials));
}

static void OwnedFree(void* element) {
  Owned* owned = element;
  ++free_calls;
  if (owned->serial >= 0 &&
      owned->serial < (int)(sizeof(freed_serials) / sizeof(freed_serials[0]))) {
    ++freed_serials[owned->serial];
  }
  free(owned->payload);
  owned->payload = NULL;
}

static void CountMapCallsWithNullAux(void* element, void* auxiliary) {
  (void)element;
  ++null_aux_calls;
  if (auxiliary != NULL) null_aux_was_nonnull = 1;
}

static void MapVectorValues(void* element, void* auxiliary) {
  int* value = element;
  VectorMapState* state = auxiliary;
  if (state->count < (int)(sizeof(state->values) / sizeof(state->values[0]))) {
    state->values[state->count] = *value;
  }
  ++state->count;
  *value += state->increment;
}

static void MapHashEntries(void* element, void* auxiliary) {
  Entry* entry = element;
  HashMapState* state = auxiliary;
  if (entry->key < 0 ||
      entry->key >= (int)(sizeof(state->seen) / sizeof(state->seen[0]))) {
    state->out_of_range = 1;
  } else {
    if (state->seen[entry->key]) {
      state->duplicate = 1;
    }
    state->seen[entry->key] = 1;
  }
  ++state->count;
  state->sum += entry->value;
  entry->value += state->increment;
}

static void CountAndSumEntries(void* element, void* auxiliary) {
  const Entry* entry = element;
  LargeMapState* state = auxiliary;
  ++state->count;
  state->sum += entry->value;
}

static Blob MakeBlob(int seed) {
  Blob blob;
  int byte;
  for (byte = 0; byte < (int)sizeof(blob.bytes); ++byte) {
    blob.bytes[byte] = (unsigned char)(seed * 11 + byte);
  }
  return blob;
}

static OddRecord MakeOddRecord(int key) {
  OddRecord record;
  int byte;
  record.key = (unsigned char)key;
  for (byte = 0; byte < (int)sizeof(record.payload); ++byte) {
    record.payload[byte] = (unsigned char)(key * 13 + byte);
  }
  return record;
}

static void AssertIntVectorEquals(Test* test, Vector* values,
                                  const int* expected, int expectedCount) {
  int i;
  ASSERT_INT_EQ(VectorLength(values), expectedCount);
  for (i = 0; i < expectedCount; ++i) {
    ASSERT_INT_EQ(*(int*)VectorNth(values, i), expected[i]);
  }
}

// Run only the invalid call in the child. A normal return or SIGSEGV is not
// the documented assertion failure. Don't leave core dumps for expected aborts.
static pid_t ForkForAbortCheck(FILE* diagnostics) {
  pid_t child = fork();
  if (child == 0) {
    if (diagnostics != NULL && dup2(fileno(diagnostics), STDERR_FILENO) < 0) _exit(1);
    struct rlimit noCore = {0, 0};
    if (setrlimit(RLIMIT_CORE, &noCore) != 0) _exit(1);
  }
  return child;
}

static void CheckAborted(Test* test, pid_t child, const char* call, FILE* diagnostics) {
  if (child > 0) {
    int status;
    pid_t waited;
    do {
      waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited == child && WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT) return;
  }
  test->success = false;
  snprintf(test->error, sizeof(test->error), "Expected SIGABRT: %s", call);
  LOG_INFO("%s", test->error);
  // Show the child's diagnostic (including sanitizer output) only on failure.
  if (diagnostics != NULL) {
    rewind(diagnostics);
    char line[1024];
    while (fgets(line, sizeof(line), diagnostics) != NULL) fputs(line, stderr);
  }
}

#define EXPECT_ABORT(call) do {                         \
  FILE* diagnostics = tmpfile();                        \
  pid_t child = ForkForAbortCheck(diagnostics);          \
  if (child == 0) { (void)(call); _exit(0); }           \
  CheckAborted(test, child, #call, diagnostics);         \
  if (diagnostics != NULL) fclose(diagnostics);          \
} while (0)

// Vector tests

TEST(Vector_NewRejectsInvalidSizes) {
  Vector v;
  EXPECT_ABORT(VectorNew(&v, 0, NULL, 1));
  EXPECT_ABORT(VectorNew(&v, -1, NULL, 1));
  EXPECT_ABORT(VectorNew(&v, sizeof(int), NULL, -1));
}

TEST(Vector_RejectsInvalidPositions) {
  Vector v;
  int value = 42;
  VectorNew(&v, sizeof(value), NULL, 4);
  VectorAppend(&v, &value);  // Length 1: index 1 is valid only for insertion.
  EXPECT_ABORT(VectorNth(&v, -1));
  EXPECT_ABORT(VectorNth(&v, 1));
  EXPECT_ABORT(VectorReplace(&v, &value, -1));
  EXPECT_ABORT(VectorReplace(&v, &value, 1));
  EXPECT_ABORT(VectorDelete(&v, -1));
  EXPECT_ABORT(VectorDelete(&v, 1));
  EXPECT_ABORT(VectorInsert(&v, &value, -1));
  EXPECT_ABORT(VectorInsert(&v, &value, 2));
  VectorDispose(&v);
}

TEST(Vector_SearchRejectsInvalidArguments) {
  Vector v;
  int key = 42;
  VectorNew(&v, sizeof(key), NULL, 4);
  VectorAppend(&v, &key);
  EXPECT_ABORT(VectorSearch(&v, &key, IntCompare, -1, false));
  EXPECT_ABORT(VectorSearch(&v, &key, IntCompare, 2, false));
  EXPECT_ABORT(VectorSearch(&v, NULL, IntCompare, 0, false));
  EXPECT_ABORT(VectorSearch(&v, &key, NULL, 0, false));
  EXPECT_ABORT(VectorSearch(&v, &key, IntCompare, -1, true));
  EXPECT_ABORT(VectorSearch(&v, &key, IntCompare, 2, true));
  EXPECT_ABORT(VectorSearch(&v, NULL, IntCompare, 0, true));
  EXPECT_ABORT(VectorSearch(&v, &key, NULL, 0, true));
  VectorDispose(&v);
}

TEST(Vector_SortAndMapRejectNullCallbacks) {
  Vector v;
  VectorNew(&v, sizeof(int), NULL, 1);
  EXPECT_ABORT(VectorSort(&v, NULL));
  EXPECT_ABORT(VectorMap(&v, NULL, NULL));
  VectorDispose(&v);
}

TEST(Vector_ReinitializeAfterDispose) {
  Vector values;
  int first = 11;
  int second = 29;

  VectorNew(&values, sizeof(int), NULL, 2);
  VectorAppend(&values, &first);
  VectorDispose(&values);

  VectorNew(&values, sizeof(int), NULL, 1);
  ASSERT_INT_EQ(VectorLength(&values), 0);
  VectorAppend(&values, &second);
  ASSERT_INT_EQ(VectorLength(&values), 1);
  ASSERT_INT_EQ(*(int*)VectorNth(&values, 0), 29);
  VectorDispose(&values);
}

TEST(Vector_DefaultAllocationGrows) {
  Vector values;
  int i;
  VectorNew(&values, sizeof(int), NULL, 0);
  for (i = 0; i < 32; ++i) {
    VectorAppend(&values, &i);
  }
  ASSERT_INT_EQ(VectorLength(&values), 32);
  for (i = 0; i < 32; ++i) {
    ASSERT_INT_EQ(*(int*)VectorNth(&values, i), i);
  }
  VectorDispose(&values);
}

TEST(Vector_AppendCopiesElement) {
  Vector values;
  Blob source = MakeBlob(7);
  Blob expected = source;
  Blob* stored;

  VectorNew(&values, sizeof(Blob), NULL, 1);
  ASSERT_INT_EQ(VectorLength(&values), 0);
  VectorAppend(&values, &source);
  ASSERT_INT_EQ(VectorLength(&values), 1);
  memset(&source, 0, sizeof(source));
  stored = VectorNth(&values, 0);
  ASSERT_PTR_NEQ(stored, NULL);
  ASSERT_MEM_EQ(stored, &expected, sizeof(expected));
  VectorDispose(&values);
}

TEST(Vector_NthReturnsWritableElement) {
  Vector values;
  int value = 12;
  int* stored;

  VectorNew(&values, sizeof(int), NULL, 1);
  VectorAppend(&values, &value);
  stored = VectorNth(&values, 0);
  ASSERT_PTR_NEQ(stored, NULL);
  *stored = 91;
  stored = VectorNth(&values, 0);
  ASSERT_PTR_NEQ(stored, NULL);
  ASSERT_INT_EQ(*stored, 91);
  VectorDispose(&values);
}

TEST(Vector_MapAllowsNullAuxiliaryData) {
  Vector values;
  int i;

  VectorNew(&values, sizeof(int), NULL, 2);
  for (i = 0; i < 4; ++i) VectorAppend(&values, &i);
  null_aux_calls = 0;
  null_aux_was_nonnull = 0;
  VectorMap(&values, CountMapCallsWithNullAux, NULL);
  ASSERT_INT_EQ(null_aux_calls, 4);
  ASSERT_INT_EQ(null_aux_was_nonnull, 0);
  VectorDispose(&values);
}

TEST(Vector_SortEmptyAndSingleton) {
  Vector values;
  int value = 42;

  VectorNew(&values, sizeof(int), NULL, 1);
  VectorSort(&values, IntCompare);
  ASSERT_INT_EQ(VectorLength(&values), 0);
  VectorAppend(&values, &value);
  VectorSort(&values, IntCompare);
  int* stored = VectorNth(&values, 0);
  ASSERT_PTR_NEQ(stored, NULL);
  ASSERT_INT_EQ(*stored, 42);
  VectorDispose(&values);
}

TEST(Vector_AppendOddSizedElementsAcrossGrowth) {
  Vector values;
  int i;

  VectorNew(&values, sizeof(Blob), NULL, 2);
  for (i = 0; i < 65; ++i) {
    Blob blob = MakeBlob(i);
    VectorAppend(&values, &blob);
  }
  ASSERT_INT_EQ(VectorLength(&values), 65);
  for (i = 0; i < 65; ++i) {
    Blob expected = MakeBlob(i);
    ASSERT_MEM_EQ(VectorNth(&values, i), &expected, sizeof(expected));
  }
  VectorDispose(&values);
}

TEST(Vector_OddSizedRecordsSupportMutations) {
  Vector values;
  OddRecord first = MakeOddRecord(1);
  OddRecord third = MakeOddRecord(3);
  OddRecord fourth = MakeOddRecord(4);
  OddRecord second = MakeOddRecord(2);
  OddRecord fifth = MakeOddRecord(5);
  OddRecord expected[3];
  int i;

  ASSERT_INT_EQ((int)sizeof(OddRecord), 7);
  VectorNew(&values, sizeof(OddRecord), NULL, 3);
  VectorAppend(&values, &first);
  VectorAppend(&values, &third);
  VectorAppend(&values, &fourth);
  VectorInsert(&values, &second, 1);
  VectorDelete(&values, 2);
  VectorReplace(&values, &fifth, 2);
  expected[0] = first;
  expected[1] = second;
  expected[2] = fifth;
  ASSERT_INT_EQ(VectorLength(&values), 3);
  for (i = 0; i < 3; ++i) {
    ASSERT_MEM_EQ(VectorNth(&values, i), &expected[i], sizeof(OddRecord));
  }
  VectorDispose(&values);
}

TEST(Vector_InsertIntoEmpty) {
  Vector values;
  int value = 14;
  VectorNew(&values, sizeof(int), NULL, 1);
  VectorInsert(&values, &value, 0);
  ASSERT_INT_EQ(VectorLength(&values), 1);
  ASSERT_INT_EQ(*(int*)VectorNth(&values, 0), 14);
  VectorDispose(&values);
}

TEST(Vector_InsertAtFront) {
  Vector values;
  const int initial[] = {2, 3};
  const int expected[] = {1, 2, 3};
  int inserted = 1;
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 0; i < 2; ++i) VectorAppend(&values, &initial[i]);
  VectorInsert(&values, &inserted, 0);
  AssertIntVectorEquals(test, &values, expected, 3);
  VectorDispose(&values);
}

TEST(Vector_InsertInMiddle) {
  Vector values;
  const int initial[] = {1, 3, 4};
  const int expected[] = {1, 2, 3, 4};
  int inserted = 2;
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 0; i < 3; ++i) VectorAppend(&values, &initial[i]);
  VectorInsert(&values, &inserted, 1);
  AssertIntVectorEquals(test, &values, expected, 4);
  VectorDispose(&values);
}

TEST(Vector_InsertAtEnd) {
  Vector values;
  const int initial[] = {1, 2};
  const int expected[] = {1, 2, 3};
  int inserted = 3;
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 0; i < 2; ++i) VectorAppend(&values, &initial[i]);
  VectorInsert(&values, &inserted, VectorLength(&values));
  AssertIntVectorEquals(test, &values, expected, 3);
  VectorDispose(&values);
}

TEST(Vector_InsertAtCapacity) {
  Vector values;
  const int expected[] = {10, 15, 20, 30};
  int initial[] = {10, 20, 30};
  int inserted = 15;
  int i;

  VectorNew(&values, sizeof(int), NULL, 3);
  for (i = 0; i < 3; ++i) VectorAppend(&values, &initial[i]);
  VectorInsert(&values, &inserted, 1);
  AssertIntVectorEquals(test, &values, expected, 4);
  VectorDispose(&values);
}

TEST(Vector_ReplacePreservesLengthAndCopiesElement) {
  Vector values;
  int initial[] = {10, 20, 30};
  int replacement = 99;
  int i;

  VectorNew(&values, sizeof(int), NULL, 3);
  for (i = 0; i < 3; ++i) VectorAppend(&values, &initial[i]);
  VectorReplace(&values, &replacement, 1);
  replacement = -1;
  ASSERT_INT_EQ(VectorLength(&values), 3);
  ASSERT_INT_EQ(*(int*)VectorNth(&values, 1), 99);
  VectorDispose(&values);
}

TEST(Vector_ReplaceCallsFree) {
  Vector values;
  Owned original = MakeOwned(1, 0, "old");
  Owned replacement = MakeOwned(2, 1, "new");
  Owned* stored;

  ASSERT_PTR_NEQ(original.payload, NULL);
  ASSERT_PTR_NEQ(replacement.payload, NULL);
  ResetFreeTracking();
  VectorNew(&values, sizeof(Owned), OwnedFree, 1);
  VectorAppend(&values, &original);
  VectorReplace(&values, &replacement, 0);
  ASSERT_INT_EQ(free_calls, 1);
  ASSERT_INT_EQ(freed_serials[0], 1);
  stored = VectorNth(&values, 0);
  ASSERT_INT_EQ(stored->key, 2);
  ASSERT_STR_EQ(stored->payload, "new");
  VectorDispose(&values);
  ASSERT_INT_EQ(free_calls, 2);
  ASSERT_INT_EQ(freed_serials[1], 1);
}

TEST(Vector_DeleteFront) {
  Vector values;
  const int expected[] = {2, 3, 4};
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 1; i <= 4; ++i) VectorAppend(&values, &i);
  VectorDelete(&values, 0);
  AssertIntVectorEquals(test, &values, expected, 3);
  VectorDispose(&values);
}

TEST(Vector_DeleteMiddle) {
  Vector values;
  const int expected[] = {1, 2, 4, 5};
  int i;

  VectorNew(&values, sizeof(int), NULL, 5);
  for (i = 1; i <= 5; ++i) VectorAppend(&values, &i);
  VectorDelete(&values, 2);
  AssertIntVectorEquals(test, &values, expected, 4);
  VectorDispose(&values);
}

TEST(Vector_DeleteLast) {
  Vector values;
  const int expected[] = {1, 2, 3};
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 1; i <= 4; ++i) VectorAppend(&values, &i);
  VectorDelete(&values, 3);
  AssertIntVectorEquals(test, &values, expected, 3);
  VectorDispose(&values);
}

TEST(Vector_DeleteCallsFree) {
  Vector values;
  Owned first = MakeOwned(1, 0, "first");
  Owned second = MakeOwned(2, 1, "second");

  ASSERT_PTR_NEQ(first.payload, NULL);
  ASSERT_PTR_NEQ(second.payload, NULL);
  ResetFreeTracking();
  VectorNew(&values, sizeof(Owned), OwnedFree, 2);
  VectorAppend(&values, &first);
  VectorAppend(&values, &second);
  VectorDelete(&values, 0);
  ASSERT_INT_EQ(free_calls, 1);
  ASSERT_INT_EQ(freed_serials[0], 1);
  ASSERT_INT_EQ(((Owned*)VectorNth(&values, 0))->key, 2);
  VectorDispose(&values);
  ASSERT_INT_EQ(free_calls, 2);
  ASSERT_INT_EQ(freed_serials[1], 1);
}

TEST(Vector_DisposeCallsFreeForEveryLiveElement) {
  Vector values;
  int i;

  ResetFreeTracking();
  VectorNew(&values, sizeof(Owned), OwnedFree, 3);
  for (i = 0; i < 12; ++i) {
    Owned owned = MakeOwned(i, i, "owned");
    ASSERT_PTR_NEQ(owned.payload, NULL);
    VectorAppend(&values, &owned);
  }
  VectorDispose(&values);
  ASSERT_INT_EQ(free_calls, 12);
  for (i = 0; i < 12; ++i) ASSERT_INT_EQ(freed_serials[i], 1);
}

TEST(Vector_SortReverseOrderAndDuplicates) {
  Vector values;
  const int input[] = {7, 3, 7, 1, 9, 3, 2};
  const int expected[] = {1, 2, 3, 3, 7, 7, 9};
  int i;

  VectorNew(&values, sizeof(int), NULL, 2);
  for (i = 0; i < 7; ++i) VectorAppend(&values, &input[i]);
  VectorSort(&values, IntCompare);
  AssertIntVectorEquals(test, &values, expected, 7);
  VectorDispose(&values);
}

TEST(Vector_OddSizedRecordsSupportSortAndSearch) {
  const int keys[] = {8, 2, 9, 1, 6};
  const int expectedKeys[] = {1, 2, 6, 8, 9};
  Vector values;
  OddRecord key;
  int i;

  ASSERT_INT_EQ((int)sizeof(OddRecord), 7);
  VectorNew(&values, sizeof(OddRecord), NULL, 2);
  for (i = 0; i < 5; ++i) {
    OddRecord record = MakeOddRecord(keys[i]);
    VectorAppend(&values, &record);
  }
  VectorSort(&values, OddRecordCompare);
  for (i = 0; i < 5; ++i) {
    OddRecord expected = MakeOddRecord(expectedKeys[i]);
    OddRecord* stored = VectorNth(&values, i);
    ASSERT_PTR_NEQ(stored, NULL);
    ASSERT_MEM_EQ(stored, &expected, sizeof(OddRecord));
  }
  key = MakeOddRecord(6);
  ASSERT_INT_EQ(VectorSearch(&values, &key, OddRecordCompare, 0, true), 2);
  key = MakeOddRecord(9);
  ASSERT_INT_EQ(VectorSearch(&values, &key, OddRecordCompare, 3, true), 4);
  key = MakeOddRecord(2);
  ASSERT_INT_EQ(VectorSearch(&values, &key, OddRecordCompare, 2, true), -1);
  key = MakeOddRecord(8);
  ASSERT_INT_EQ(VectorSearch(&values, &key, OddRecordCompare, 0, false), 3);
  VectorDispose(&values);
}

TEST(Vector_LinearSearchBoundaries) {
  Vector values;
  const int input[] = {8, 3, 11, 1, 6};
  int key = 8;
  int i;

  VectorNew(&values, sizeof(int), NULL, 2);
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, false), -1);
  for (i = 0; i < 5; ++i) VectorAppend(&values, &input[i]);
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, false), 0);
  key = 6;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, false), 4);
  key = 11;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 2, false), 2);
  key = 8;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 1, false), -1);
  key = 99;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, false), -1);
  key = 6;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare,
                             VectorLength(&values), false),
                -1);
  VectorDispose(&values);
}

TEST(Vector_SortedSearchBoundaries) {
  Vector values;
  int i;
  int key = 0;

  VectorNew(&values, sizeof(int), NULL, 2);
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, true), -1);
  for (i = 0; i < 10; ++i) VectorAppend(&values, &i);
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, true), 0);
  key = 9;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, true), 9);
  key = 5;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 5, true), 5);
  key = 4;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 5, true), -1);
  key = 10;
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare, 0, true), -1);
  ASSERT_INT_EQ(VectorSearch(&values, &key, IntCompare,
                             VectorLength(&values), true),
                -1);
  VectorDispose(&values);
}

TEST(Vector_SortedSearchUsesBinarySearch) {
  const int kElementCount = 4096;
  const int kMaxBinaryComparisons = 32;
  Vector values;
  int key;
  int result;
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 0; i < kElementCount; ++i) VectorAppend(&values, &i);
  key = kElementCount + 1;
  comparison_calls = 0;
  result = VectorSearch(&values, &key, CountingIntCompare, 0, false);
  ASSERT_INT_EQ(result, -1);
  ASSERT_INT_EQ(comparison_calls, kElementCount);

  comparison_calls = 0;
  result = VectorSearch(&values, &key, CountingIntCompare, 0, true);
  ASSERT_INT_EQ(result, -1);
  ASSERT_INT_LE(comparison_calls, kMaxBinaryComparisons);
  key = 1000;
  comparison_calls = 0;
  result = VectorSearch(&values, &key, CountingIntCompare, 2048, true);
  ASSERT_INT_EQ(result, -1);
  ASSERT_INT_LE(comparison_calls, kMaxBinaryComparisons);
  VectorDispose(&values);
}

TEST(Vector_MapUsesOrderAndAuxiliaryData) {
  Vector values;
  const int input[] = {4, 1, 9, 2};
  VectorMapState state;
  int i;

  VectorNew(&values, sizeof(int), NULL, 1);
  memset(&state, 0, sizeof(state));
  state.increment = 10;
  VectorMap(&values, MapVectorValues, &state);
  ASSERT_INT_EQ(state.count, 0);
  for (i = 0; i < 4; ++i) VectorAppend(&values, &input[i]);
  VectorMap(&values, MapVectorValues, &state);
  ASSERT_INT_EQ(state.count, 4);
  for (i = 0; i < 4; ++i) {
    ASSERT_INT_EQ(state.values[i], input[i]);
    ASSERT_INT_EQ(*(int*)VectorNth(&values, i), input[i] + 10);
  }
  VectorDispose(&values);
}

TEST(Vector_PermutationSortMedium) {
  const int kCount = 20011;
  const int kMultiplier = 7919;
  Vector values;
  int i;

  VectorNew(&values, sizeof(int), NULL, 4);
  for (i = 0; i < kCount; ++i) {
    int value = (int)(((long long)i * kMultiplier) % kCount);
    VectorAppend(&values, &value);
  }
  ASSERT_INT_EQ(VectorLength(&values), kCount);
  VectorSort(&values, IntCompare);
  for (i = 0; i < kCount; ++i) {
    ASSERT_INT_EQ(*(int*)VectorNth(&values, i), i);
  }
  VectorDispose(&values);
}

TEST(Vector_RepeatedInteriorDeleteMedium) {
  const int kCount = 5000;
  Vector values;
  int* model = calloc(kCount, sizeof(int));
  int count = kCount;
  int step = 0;
  int i;

  ASSERT_PTR_NEQ(model, NULL);
  VectorNew(&values, sizeof(int), NULL, 3);
  for (i = 0; i < kCount; ++i) {
    model[i] = i;
    VectorAppend(&values, &i);
  }
  while (count > 0) {
    const int position = (int)(((long long)step * 97) % count);
    VectorDelete(&values, position);
    memmove(model + position, model + position + 1,
            sizeof(int) * (count - position - 1));
    --count;
    ++step;
    ASSERT_INT_EQ(VectorLength(&values), count);
    if (count < 32 || count % 257 == 0) {
      for (i = 0; i < count; ++i) {
        ASSERT_INT_EQ(*(int*)VectorNth(&values, i), model[i]);
      }
    }
  }
  VectorDispose(&values);
  free(model);
}

// HashSet tests

static int OutOfRangeHash(const void* element, int numBuckets) {
  (void)element;
  return numBuckets;  // Valid bucket indices end at numBuckets - 1.
}

static int NegativeHash(const void* element, int numBuckets) {
  (void)element;
  (void)numBuckets;
  return -1;
}

TEST(HashSet_NewRejectsInvalidArguments) {
  HashSet set;
  EXPECT_ABORT(HashSetNew(&set, 0, 3, EntryHash, EntryCompare, NULL));
  EXPECT_ABORT(HashSetNew(&set, -1, 3, EntryHash, EntryCompare, NULL));
  EXPECT_ABORT(HashSetNew(&set, sizeof(Entry), 0, EntryHash, EntryCompare, NULL));
  EXPECT_ABORT(HashSetNew(&set, sizeof(Entry), -1, EntryHash, EntryCompare, NULL));
  EXPECT_ABORT(HashSetNew(&set, sizeof(Entry), 3, NULL, EntryCompare, NULL));
  EXPECT_ABORT(HashSetNew(&set, sizeof(Entry), 3, EntryHash, NULL, NULL));
}

TEST(HashSet_RejectsOutOfRangeHash) {
  HashSet upper, negative;
  Entry entry = {1, 10};
  HashSetNew(&upper, sizeof(Entry), 3, OutOfRangeHash, EntryCompare, NULL);
  EXPECT_ABORT(HashSetEnter(&upper, &entry));
  EXPECT_ABORT(HashSetLookup(&upper, &entry));
  HashSetDispose(&upper);
  HashSetNew(&negative, sizeof(Entry), 3, NegativeHash, EntryCompare, NULL);
  EXPECT_ABORT(HashSetEnter(&negative, &entry));
  EXPECT_ABORT(HashSetLookup(&negative, &entry));
  HashSetDispose(&negative);
}

TEST(HashSet_EnterAndLookupRejectNullElement) {
  HashSet set;
  HashSetNew(&set, sizeof(Entry), 3, ConstantEntryHash, EntryCompare, NULL);
  EXPECT_ABORT(HashSetEnter(&set, NULL));
  EXPECT_ABORT(HashSetLookup(&set, NULL));
  HashSetDispose(&set);
}

TEST(HashSet_MapRejectsNullCallback) {
  HashSet set;
  HashSetNew(&set, sizeof(Entry), 3, EntryHash, EntryCompare, NULL);
  EXPECT_ABORT(HashSetMap(&set, NULL, NULL));
  HashSetDispose(&set);
}

TEST(HashSet_ReinitializeAfterDispose) {
  HashSet set;
  Entry first = {3, 30};
  Entry second = {8, 80};

  HashSetNew(&set, sizeof(Entry), 5, EntryHash, EntryCompare, NULL);
  HashSetDispose(&set);

  HashSetNew(&set, sizeof(Entry), 3, EntryHash, EntryCompare, NULL);
  HashSetEnter(&set, &first);
  HashSetDispose(&set);

  HashSetNew(&set, sizeof(Entry), 11, EntryHash, EntryCompare, NULL);
  ASSERT_INT_EQ(HashSetCount(&set), 0);
  ASSERT_PTR_EQ(HashSetLookup(&set, &first), NULL);
  HashSetEnter(&set, &second);
  ASSERT_INT_EQ(HashSetCount(&set), 1);
  ASSERT_PTR_NEQ(HashSetLookup(&set, &second), NULL);
  HashSetDispose(&set);
}

TEST(HashSet_FirstEnterCopiesAndCanBeLookedUp) {
  HashSet set;
  Entry source = {7, 70};
  Entry key = {7, 0};
  Entry* found;

  HashSetNew(&set, sizeof(Entry), 5, EntryHash, EntryCompare, NULL);
  ASSERT_INT_EQ(HashSetCount(&set), 0);
  HashSetEnter(&set, &source);
  source.value = -1;
  ASSERT_INT_EQ(HashSetCount(&set), 1);
  found = HashSetLookup(&set, &key);
  ASSERT_PTR_NEQ(found, NULL);
  ASSERT_INT_EQ(found->key, 7);
  ASSERT_INT_EQ(found->value, 70);
  HashSetDispose(&set);
}

TEST(HashSet_MissingLookupReturnsNull) {
  HashSet set;
  Entry key = {99, 0};
  Entry first = {1, 10};
  Entry second = {2, 20};
  HashSetNew(&set, sizeof(Entry), 5, ConstantEntryHash, EntryCompare, NULL);
  ASSERT_PTR_EQ(HashSetLookup(&set, &key), NULL);

  HashSetEnter(&set, &first);
  HashSetEnter(&set, &second);
  ASSERT_INT_EQ(HashSetCount(&set), 2);
  ASSERT_PTR_EQ(HashSetLookup(&set, &key), NULL);
  HashSetDispose(&set);
}

TEST(HashSet_MapAllowsNullAuxiliaryData) {
  HashSet set;
  int i;

  HashSetNew(&set, sizeof(Entry), 5, EntryHash, EntryCompare, NULL);
  for (i = 0; i < 6; ++i) {
    Entry entry = {i, i * 10};
    HashSetEnter(&set, &entry);
  }
  null_aux_calls = 0;
  null_aux_was_nonnull = 0;
  HashSetMap(&set, CountMapCallsWithNullAux, NULL);
  ASSERT_INT_EQ(null_aux_calls, 6);
  ASSERT_INT_EQ(null_aux_was_nonnull, 0);
  HashSetDispose(&set);
}

TEST(HashSet_HashFunctionReceivesConfiguredBucketCount) {
  HashSet set;
  Entry entry = {12, 1};
  Entry* found;

  last_hash_num_buckets = -1;
  HashSetNew(&set, sizeof(Entry), 17, SpyEntryHash, EntryCompare, NULL);
  HashSetEnter(&set, &entry);
  ASSERT_INT_EQ(last_hash_num_buckets, 17);
  last_hash_num_buckets = -1;
  found = HashSetLookup(&set, &entry);
  ASSERT_PTR_NEQ(found, NULL);
  ASSERT_INT_EQ(last_hash_num_buckets, 17);
  HashSetDispose(&set);
}

TEST(HashSet_ForcedCollisionPreservesAllEntries) {
  HashSet set;
  Entry entries[] = {{4, 40}, {9, 90}, {14, 140}, {2, 20}, {7, 70}};
  int i;

  HashSetNew(&set, sizeof(Entry), 7, ConstantEntryHash, EntryCompare, NULL);
  for (i = 0; i < 5; ++i) HashSetEnter(&set, &entries[i]);
  ASSERT_INT_EQ(HashSetCount(&set), 5);
  for (i = 0; i < 5; ++i) {
    Entry key = {entries[i].key, 0};
    Entry* found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, entries[i].value);
  }
  HashSetDispose(&set);
}

TEST(HashSet_OddSizedElements) {
  HashSet set;
  int i;

  ASSERT_INT_EQ((int)sizeof(OddRecord), 7);
  HashSetNew(&set, sizeof(OddRecord), 7,
             OddRecordHash, OddRecordCompare, NULL);
  for (i = 0; i < 40; ++i) {
    OddRecord record = MakeOddRecord(i);
    HashSetEnter(&set, &record);
    memset(&record, 0, sizeof(record));
  }
  ASSERT_INT_EQ(HashSetCount(&set), 40);
  for (i = 0; i < 40; ++i) {
    OddRecord key = MakeOddRecord(i);
    OddRecord* found = HashSetLookup(&set, &key);
    OddRecord expected = MakeOddRecord(i);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_MEM_EQ(found, &expected, sizeof(OddRecord));
  }
  {
    OddRecord replacement = MakeOddRecord(17);
    OddRecord key = MakeOddRecord(17);
    OddRecord* found;
    replacement.payload[5] = 255;
    HashSetEnter(&set, &replacement);
    ASSERT_INT_EQ(HashSetCount(&set), 40);
    found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_MEM_EQ(found, &replacement, sizeof(OddRecord));
  }
  HashSetDispose(&set);
}

TEST(HashSet_ReplaceMiddleOfCollisionChain) {
  HashSet set;
  Entry entries[7];
  Entry replacement = {3, 999};
  int i;

  HashSetNew(&set, sizeof(Entry), 3, ConstantEntryHash, EntryCompare, NULL);
  for (i = 0; i < 7; ++i) {
    entries[i].key = i;
    entries[i].value = i * 10;
    HashSetEnter(&set, &entries[i]);
  }
  HashSetEnter(&set, &replacement);
  ASSERT_INT_EQ(HashSetCount(&set), 7);
  for (i = 0; i < 7; ++i) {
    Entry key = {i, 0};
    Entry* found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, i == 3 ? 999 : i * 10);
  }
  HashSetDispose(&set);
}

TEST(HashSet_ReplacementKeepsCount) {
  HashSet set;
  Entry first = {5, 10};
  Entry replacement = {5, 20};
  Entry* found;

  HashSetNew(&set, sizeof(Entry), 3, EntryHash, EntryCompare, NULL);
  HashSetEnter(&set, &first);
  HashSetEnter(&set, &replacement);
  ASSERT_INT_EQ(HashSetCount(&set), 1);
  found = HashSetLookup(&set, &first);
  ASSERT_PTR_NEQ(found, NULL);
  ASSERT_INT_EQ(found->value, 20);
  HashSetDispose(&set);
}

TEST(HashSet_ReplacementCallsFreeFunction) {
  HashSet set;
  Owned original = MakeOwned(5, 0, "old");
  Owned replacement = MakeOwned(5, 1, "new");
  Owned key = {5, -1, NULL};
  Owned* found;

  ASSERT_PTR_NEQ(original.payload, NULL);
  ASSERT_PTR_NEQ(replacement.payload, NULL);
  ResetFreeTracking();
  HashSetNew(&set, sizeof(Owned), 3, OwnedHash, OwnedCompare, OwnedFree);
  HashSetEnter(&set, &original);
  HashSetEnter(&set, &replacement);
  ASSERT_INT_EQ(free_calls, 1);
  ASSERT_INT_EQ(freed_serials[0], 1);
  found = HashSetLookup(&set, &key);
  ASSERT_PTR_NEQ(found, NULL);
  ASSERT_INT_EQ(found->serial, 1);
  ASSERT_STR_EQ(found->payload, "new");
  HashSetDispose(&set);
  ASSERT_INT_EQ(free_calls, 2);
  ASSERT_INT_EQ(freed_serials[1], 1);
}

TEST(HashSet_DisposeFreesEveryLiveElement) {
  HashSet set;
  int i;

  ResetFreeTracking();
  HashSetNew(&set, sizeof(Owned), 7, OwnedHash, OwnedCompare, OwnedFree);
  for (i = 0; i < 20; ++i) {
    Owned owned = MakeOwned(i, i, "live");
    ASSERT_PTR_NEQ(owned.payload, NULL);
    HashSetEnter(&set, &owned);
  }
  HashSetDispose(&set);
  ASSERT_INT_EQ(free_calls, 20);
  for (i = 0; i < 20; ++i) ASSERT_INT_EQ(freed_serials[i], 1);
}

TEST(HashSet_MapVisitsEveryElementOnce) {
  HashSet set;
  HashMapState state;
  int i;

  HashSetNew(&set, sizeof(Entry), 11, EntryHash, EntryCompare, NULL);
  memset(&state, 0, sizeof(state));
  state.increment = 7;
  HashSetMap(&set, MapHashEntries, &state);
  ASSERT_INT_EQ(state.count, 0);
  for (i = 0; i < 80; ++i) {
    Entry entry = {i, i * 3};
    HashSetEnter(&set, &entry);
  }
  HashSetMap(&set, MapHashEntries, &state);
  ASSERT_INT_EQ(state.count, 80);
  ASSERT_INT_EQ(state.duplicate, 0);
  ASSERT_INT_EQ(state.out_of_range, 0);
  ASSERT_LONG_EQ(state.sum, 3L * 79L * 80L / 2L);
  for (i = 0; i < 80; ++i) {
    Entry key = {i, 0};
    Entry* found;
    ASSERT_INT_EQ(state.seen[i], 1);
    found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, i * 3 + 7);
  }
  HashSetDispose(&set);
}

TEST(HashSet_LargeDistributedWorkload) {
  const int kCount = 50000;
  HashSet set;
  LargeMapState state = {0, 0};
  int i;

  HashSetNew(&set, sizeof(Entry), 1009, EntryHash, EntryCompare, NULL);
  for (i = 0; i < kCount; ++i) {
    Entry entry = {i, i * 2};
    HashSetEnter(&set, &entry);
  }
  ASSERT_INT_EQ(HashSetCount(&set), kCount);
  for (i = 0; i < kCount; ++i) {
    Entry key = {i, 0};
    Entry* found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, i * 2);
  }
  HashSetMap(&set, CountAndSumEntries, &state);
  ASSERT_INT_EQ(state.count, kCount);
  ASSERT_LONG_EQ(state.sum, (long)kCount * (kCount - 1));
  HashSetDispose(&set);
}

TEST(HashSet_ReplacementStress) {
  const int kKeyCount = 97;
  const int kOperations = 20000;
  HashSet set;
  int operation;
  int keyValue;

  HashSetNew(&set, sizeof(Entry), 101, EntryHash, EntryCompare, NULL);
  for (operation = 0; operation < kOperations; ++operation) {
    Entry entry = {operation % kKeyCount, operation};
    HashSetEnter(&set, &entry);
  }
  ASSERT_INT_EQ(HashSetCount(&set), kKeyCount);
  for (keyValue = 0; keyValue < kKeyCount; ++keyValue) {
    Entry key = {keyValue, 0};
    Entry* found = HashSetLookup(&set, &key);
    const int expected = keyValue +
        ((kOperations - 1 - keyValue) / kKeyCount) * kKeyCount;
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, expected);
  }
  HashSetDispose(&set);
}

TEST(HashSet_AllCollisionStress) {
  const int kCount = 1000;
  HashSet set;
  int i;

  HashSetNew(&set, sizeof(Entry), 13, ConstantEntryHash, EntryCompare, NULL);
  for (i = 0; i < kCount; ++i) {
    Entry entry = {i, i + 100};
    HashSetEnter(&set, &entry);
  }
  ASSERT_INT_EQ(HashSetCount(&set), kCount);
  for (i = 0; i < kCount; i += 3) {
    Entry replacement = {i, -i};
    HashSetEnter(&set, &replacement);
  }
  ASSERT_INT_EQ(HashSetCount(&set), kCount);
  for (i = 0; i < kCount; ++i) {
    Entry key = {i, 0};
    Entry* found = HashSetLookup(&set, &key);
    ASSERT_PTR_NEQ(found, NULL);
    ASSERT_INT_EQ(found->value, i % 3 == 0 ? -i : i + 100);
  }
  HashSetDispose(&set);
}

int main(int argc, char** argv) {
  LUnitOpts opts;
  LUnitOptsInit(&opts, argc, argv);

  TEST_SUITE_WITH_WEIGHT(vector_tests, 0.5);
  ADD_TEST(vector_tests, Vector_ReinitializeAfterDispose);
  ADD_TEST(vector_tests, Vector_DefaultAllocationGrows);
  ADD_TEST(vector_tests, Vector_AppendCopiesElement);
  ADD_TEST(vector_tests, Vector_NthReturnsWritableElement);
  ADD_TEST(vector_tests, Vector_NewRejectsInvalidSizes);
  ADD_TEST(vector_tests, Vector_RejectsInvalidPositions);
  ADD_TEST(vector_tests, Vector_SearchRejectsInvalidArguments);
  ADD_TEST(vector_tests, Vector_SortAndMapRejectNullCallbacks);
  ADD_TEST(vector_tests, Vector_MapAllowsNullAuxiliaryData);
  ADD_TEST(vector_tests, Vector_SortEmptyAndSingleton);
  ADD_TEST(vector_tests, Vector_AppendOddSizedElementsAcrossGrowth);
  ADD_TEST(vector_tests, Vector_OddSizedRecordsSupportMutations);
  ADD_TEST(vector_tests, Vector_InsertIntoEmpty);
  ADD_TEST(vector_tests, Vector_InsertAtFront);
  ADD_TEST(vector_tests, Vector_InsertInMiddle);
  ADD_TEST(vector_tests, Vector_InsertAtEnd);
  ADD_TEST(vector_tests, Vector_InsertAtCapacity);
  ADD_TEST(vector_tests, Vector_ReplacePreservesLengthAndCopiesElement);
  ADD_TEST(vector_tests, Vector_ReplaceCallsFree);
  ADD_TEST(vector_tests, Vector_DeleteFront);
  ADD_TEST(vector_tests, Vector_DeleteMiddle);
  ADD_TEST(vector_tests, Vector_DeleteLast);
  ADD_TEST(vector_tests, Vector_DeleteCallsFree);
  ADD_TEST(vector_tests, Vector_DisposeCallsFreeForEveryLiveElement);
  ADD_TEST(vector_tests, Vector_SortReverseOrderAndDuplicates);
  ADD_TEST(vector_tests, Vector_OddSizedRecordsSupportSortAndSearch);
  ADD_TEST(vector_tests, Vector_LinearSearchBoundaries);
  ADD_TEST(vector_tests, Vector_SortedSearchBoundaries);
  ADD_TEST(vector_tests, Vector_SortedSearchUsesBinarySearch);
  ADD_TEST(vector_tests, Vector_MapUsesOrderAndAuxiliaryData);
  ADD_TEST(vector_tests, Vector_PermutationSortMedium);
  ADD_TEST(vector_tests, Vector_RepeatedInteriorDeleteMedium);

  TEST_SUITE_WITH_WEIGHT(hashset_tests, 0.5);
  ADD_TEST(hashset_tests, HashSet_ReinitializeAfterDispose);
  ADD_TEST(hashset_tests, HashSet_FirstEnterCopiesAndCanBeLookedUp);
  ADD_TEST(hashset_tests, HashSet_MissingLookupReturnsNull);
  ADD_TEST(hashset_tests, HashSet_MapAllowsNullAuxiliaryData);
  ADD_TEST(hashset_tests, HashSet_HashFunctionReceivesConfiguredBucketCount);
  ADD_TEST(hashset_tests, HashSet_NewRejectsInvalidArguments);
  ADD_TEST(hashset_tests, HashSet_RejectsOutOfRangeHash);
  ADD_TEST(hashset_tests, HashSet_EnterAndLookupRejectNullElement);
  ADD_TEST(hashset_tests, HashSet_MapRejectsNullCallback);
  ADD_TEST(hashset_tests, HashSet_ForcedCollisionPreservesAllEntries);
  ADD_TEST(hashset_tests, HashSet_OddSizedElements);
  ADD_TEST(hashset_tests, HashSet_ReplaceMiddleOfCollisionChain);
  ADD_TEST(hashset_tests, HashSet_ReplacementKeepsCount);
  ADD_TEST(hashset_tests, HashSet_ReplacementCallsFreeFunction);
  ADD_TEST(hashset_tests, HashSet_DisposeFreesEveryLiveElement);
  ADD_TEST(hashset_tests, HashSet_MapVisitsEveryElementOnce);
  ADD_TEST(hashset_tests, HashSet_LargeDistributedWorkload);
  ADD_TEST(hashset_tests, HashSet_ReplacementStress);
  ADD_TEST(hashset_tests, HashSet_AllCollisionStress);

  TestSuite* suites[] = {&vector_tests, &hashset_tests};
  int status = ProcessTestSuites(2, suites, &opts);
  TestSuiteDispose(&vector_tests);
  TestSuiteDispose(&hashset_tests);
  return status;
}
