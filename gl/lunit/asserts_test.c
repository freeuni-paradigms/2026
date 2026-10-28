#include "gl/lunit/asserts.h"

#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "gl/lunit/lunit.h"

static void ProduceIntFailure(Test* test) {
  ASSERT_INT_EQ(1, 2);
}

void TestInts() {
  Test* test = malloc(sizeof(Test));
  for (int i = -100; i <= 100; ++i) {
    ASSERT_INT_EQ(i, i);
    ASSERT_INT_LE(i, i);
    ASSERT_INT_LE(i, i + 1);
  }
  free(test);
}

void TestLongs() {
  Test* test = malloc(sizeof(Test));
  ASSERT_LONG_EQ(0L, 0L);
  ASSERT_LONG_EQ(LONG_MIN, LONG_MIN);
  ASSERT_LONG_EQ(LONG_MAX, LONG_MAX);
  free(test);
}

void TestPointers() {
  Test* test = malloc(sizeof(Test));
  int first = 0;
  int second = 0;
  ASSERT_PTR_EQ(&first, &first);
  ASSERT_PTR_EQ(NULL, NULL);
  ASSERT_PTR_NEQ(&first, &second);
  ASSERT_PTR_NEQ(&first, NULL);
  free(test);
}

void TestChars() {
  Test* test = malloc(sizeof(Test));
  for (int i = CHAR_MIN; i <= CHAR_MAX; ++i) {
    ASSERT_CHAR_EQ(i, i);
  }
  free(test);
}

void TestStrings() {
  Test* test = malloc(sizeof(Test));  
  ASSERT_STR_EQ("", "");
  ASSERT_STR_EQ("a", "a");
  ASSERT_STR_EQ("abc", "abc");
  ASSERT_STR_NEQ("", "a");
  ASSERT_STR_NEQ("a", "");
  ASSERT_STR_NEQ("a", "b");
  ASSERT_STR_NEQ("a", "abc");
  ASSERT_STR_NEQ("abc", "a");
  ASSERT_STR_STARTS_WITH("abc", "");
  ASSERT_STR_STARTS_WITH("abc", "a");
  ASSERT_STR_STARTS_WITH("abc", "ab");
  ASSERT_STR_STARTS_WITH("abc", "abc");
  free(test);
}

void TestMems() {
  Test* test = malloc(sizeof(Test));
  ASSERT_MEM_EQ("", "", 1);
  ASSERT_MEM_EQ("a", "a", 2);
  ASSERT_MEM_EQ("abc", "abc", 3);
  free(test);
}

void TestFailureLocations() {
  Test test = {.success = true};

  ProduceIntFailure(&test);
  assert(!test.success);
  assert(strstr(test.error, "asserts_test.c:") != NULL);
  assert(strstr(test.error, "Expected 2 got 1 instead.") != NULL);
}

int main(int argc, char* argv[]) {
  TestInts();
  TestLongs();
  TestPointers();
  TestChars();
  TestStrings();
  TestMems();
  TestFailureLocations();
  return 0;
}
