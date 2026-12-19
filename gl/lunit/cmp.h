#ifndef GL_LUNIT_CMP_H_
#define GL_LUNIT_CMP_H_

#include <stdbool.h>
#include <stddef.h>

bool ByteEq(char a, char b);
void ByteEqMsg(char* msg, size_t capacity, char a, char b);

bool BoolEq(bool a, bool b);
void BoolEqMsg(char* msg, size_t capacity, bool a, bool b);

bool IntEq(int a, int b);
void IntEqMsg(char* msg, size_t capacity, int a, int b);
bool IntLE(int actual, int expected);
void IntLEMsg(char* msg, size_t capacity, int actual, int expected);

bool LongEq(long a, long b);
void LongEqMsg(char* msg, size_t capacity, long actual, long expected);

bool PtrEq(const void* a, const void* b);
void PtrEqMsg(char* msg, size_t capacity, const void* actual, const void* expected);
bool PtrNEq(const void* a, const void* b);
void PtrNEqMsg(char* msg, size_t capacity, const void* actual, const void* expected);

bool CharEq(char a, char b);
void CharEqMsg(char* msg, size_t capacity, char a, char b);

bool StrEq(char* a, char* b);
bool StrNEq(char* a, char* b);
bool StrStartsWith(char* str, char* sub_str);
void StrEqMsg(char* msg, size_t capacity, char* a, char* b);
void StrNEqMsg(char* msg, size_t capacity, char* a, char* b);
void StrStartsWithMsg(char* msg, size_t capacity, char* a, char* b);

bool MemEq(void* a, void* b, size_t size);
void MemEqMsg(char* msg, size_t capacity, void* a, void* b, size_t size);

#endif // GL_LUNIT_CMP_H_
