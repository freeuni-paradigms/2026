#ifndef GL_LUNIT_ASSERTS_H_
#define GL_LUNIT_ASSERTS_H_

#include <stdio.h>
#include <string.h>

#include "gl/lunit/cmp.h"

#define __ASSERT_EQ(cmp, msg, ...) do {				\
    if (!(cmp)(__VA_ARGS__)) {						\
      test->success = false;						\
      int assertion_prefix = snprintf(test->error, sizeof(test->error),	\
                                      "%s:%d: ", __FILE__, __LINE__);	\
      if (assertion_prefix < 0) assertion_prefix = 0;			\
      if ((size_t)assertion_prefix >= sizeof(test->error))		\
        assertion_prefix = sizeof(test->error) - 1;			\
      (msg)(test->error + assertion_prefix,                             \
            sizeof(test->error) - assertion_prefix, __VA_ARGS__);		\
      LOG_INFO("%s", test->error + assertion_prefix);			\
      return;								\
    }									\
  } while (0)

#define ASSERT_TRUE(cond) \
  __ASSERT_EQ(BoolEq, BoolEqMsg, cond, true)

#define ASSERT_FALSE(cond) \
  __ASSERT_EQ(BoolEq, BoolEqMsg, cond, false)

#define ASSERT_INT_EQ(actual, expected) \
  __ASSERT_EQ(IntEq, IntEqMsg, actual, expected)

#define ASSERT_INT_LE(actual, expected) \
  __ASSERT_EQ(IntLE, IntLEMsg, actual, expected)

#define ASSERT_LONG_EQ(actual, expected) \
  __ASSERT_EQ(LongEq, LongEqMsg, actual, expected)

#define ASSERT_PTR_EQ(actual, expected) \
  __ASSERT_EQ(PtrEq, PtrEqMsg, actual, expected)

#define ASSERT_PTR_NEQ(actual, expected) \
  __ASSERT_EQ(PtrNEq, PtrNEqMsg, actual, expected)

#define ASSERT_CHAR_EQ(actual, expected) \
  __ASSERT_EQ(CharEq, CharEqMsg, actual, expected)

#define ASSERT_BYTE_EQ(actual, expected) \
  __ASSERT_EQ(ByteEq, ByteEqMsg, actual, expected)

#define ASSERT_STR_EQ(actual, expected) \
  __ASSERT_EQ(StrEq, StrEqMsg, actual, expected)

#define ASSERT_STR_NEQ(actual, expected) \
  __ASSERT_EQ(StrNEq, StrNEqMsg, actual, expected)

#define ASSERT_STR_STARTS_WITH(str, sub_str) \
  __ASSERT_EQ(StrStartsWith, StrStartsWithMsg, str, sub_str)

#define ASSERT_MEM_EQ(actual, expected, size)	\
  __ASSERT_EQ(MemEq, MemEqMsg, actual, expected, size)

#endif // GL_LUNIT_ASSERTS_H_
