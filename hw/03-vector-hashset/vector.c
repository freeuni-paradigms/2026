#include "vector.h"

#include <stddef.h>

void VectorNew(Vector *v, int elemSize, VectorFreeFunction freefn, int initialAllocation) {
  // TODO: Implement.
}

void VectorDispose(Vector *v) {
  // TODO: Implement.
}

int VectorLength(const Vector *v) {
  // TODO: Implement.
  return 0;
}

void *VectorNth(const Vector *v, int position) {
  // TODO: Implement.
  return NULL;
}

void VectorInsert(Vector *v, const void *elemAddr, int position) {
  // TODO: Implement.
}

void VectorAppend(Vector *v, const void *elemAddr) {
  // TODO: Implement.
}

void VectorReplace(Vector *v, const void *elemAddr, int position) {
  // TODO: Implement.
}

void VectorDelete(Vector *v, int position) {
  // TODO: Implement.
}

int VectorSearch(const Vector *v, const void *key, VectorCompareFunction searchfn, int startIndex, bool isSorted) {
  // TODO: Implement.
  return -1;
}

void VectorSort(Vector *v, VectorCompareFunction comparefn) {
  // TODO: Implement.
}

void VectorMap(Vector *v, VectorMapFunction mapfn, void *auxData) {
  // TODO: Implement.
}
