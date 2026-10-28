#include "gl/lunit/cmp.h"

#include <stdio.h>
#include <string.h>

#define BYTE_TO_BINARY_PATTERN "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BINARY(byte)  \
  ((byte) & 0x80 ? '1' : '0'), \
  ((byte) & 0x40 ? '1' : '0'), \
  ((byte) & 0x20 ? '1' : '0'), \
  ((byte) & 0x10 ? '1' : '0'), \
  ((byte) & 0x08 ? '1' : '0'), \
  ((byte) & 0x04 ? '1' : '0'), \
  ((byte) & 0x02 ? '1' : '0'), \
  ((byte) & 0x01 ? '1' : '0') 

bool ByteEq(char actual, char expected) {
  return actual == expected;
}

void ByteEqMsg(char* msg, size_t capacity, char actual, char expected) {
  snprintf(msg, capacity, "Expected %c%c%c%c%c%c%c%c got %c%c%c%c%c%c%c%c instead.",
		  BYTE_TO_BINARY(expected),
		  BYTE_TO_BINARY(actual));
}

bool BoolEq(bool actual, bool expected) {
  return actual == expected;
}

void BoolEqMsg(char* msg, size_t capacity, bool actual, bool expected) {
  snprintf(msg, capacity, "Expected %s got %s instead.",
	  expected ? "true" : "false",
	  actual ? "true" : "false");
}

bool IntEq(int a, int b) {
  return a == b;
}

void IntEqMsg(char* msg, size_t capacity, int actual, int expected) {
  snprintf(msg, capacity, "Expected %d got %d instead.", expected, actual);
}

bool IntLE(int actual, int expected) {
  return actual <= expected;
}

void IntLEMsg(char* msg, size_t capacity, int actual, int expected) {
  snprintf(msg, capacity, "Expected a value no greater than %d, got %d instead.",
          expected, actual);
}

bool LongEq(long a, long b) {
  return a == b;
}

void LongEqMsg(char* msg, size_t capacity, long actual, long expected) {
  snprintf(msg, capacity, "Expected %ld got %ld instead.", expected, actual);
}

bool PtrEq(const void* a, const void* b) {
  return a == b;
}

void PtrEqMsg(char* msg, size_t capacity, const void* actual, const void* expected) {
  snprintf(msg, capacity, "Expected pointer %p got %p instead.",
          (void*)expected, (void*)actual);
}

bool PtrNEq(const void* a, const void* b) {
  return a != b;
}

void PtrNEqMsg(char* msg, size_t capacity, const void* actual, const void* expected) {
  snprintf(msg, capacity, "Did not expect pointer %p.", (void*)expected);
}

bool CharEq(char a, char b) {
  return a == b;
}

void CharEqMsg(char* msg, size_t capacity, char actual, char expected) {
  snprintf(msg, capacity, "Expected %c got %c instead.", expected, actual);
}

bool StrEq(char* a, char* b) {
  return strcmp(a, b) == 0;
}

void StrEqMsg(char* msg, size_t capacity, char* actual, char* expected) {
  snprintf(msg, capacity, "Expected %s got %s instead.", expected, actual);
}

bool StrNEq(char* a, char* b) {
  return strcmp(a, b) != 0;
}

void StrNEqMsg(char* msg, size_t capacity, char* actual, char* expected) {
  snprintf(msg, capacity, "Did not expect %s.", expected);
}

bool StrStartsWith(char* str, char* sub_str) {
  if (strlen(str) < strlen(sub_str)) {
    return false;
  }
  return strncmp(str, sub_str, strlen(sub_str)) == 0;
}

void StrStartsWithMsg(char* msg, size_t capacity, char* str, char* sub_str) {
  snprintf(msg, capacity, "%s does not start with %s.", str, sub_str);
}

bool MemEq(void* a, void* b, size_t size) {
  return memcmp(a, b, size) == 0;
}

void MemEqMsg(char* msg, size_t capacity, void* a, void* b, size_t size) {
  snprintf(msg, capacity, "MEM NOT EQUAL");
}
