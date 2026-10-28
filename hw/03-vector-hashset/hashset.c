#include "hashset.h"

#include <stddef.h>

void HashSetNew(HashSet *h, int elemSize, int numBuckets,
                HashSetHashFunction hashfn, HashSetCompareFunction comparefn, HashSetFreeFunction freefn) {
  // TODO: Implement.
}

void HashSetDispose(HashSet *h) {
  // TODO: Implement.
}

int HashSetCount(const HashSet *h) {
  // TODO: Implement.
  return 0;
}

void HashSetEnter(HashSet *h, const void *elemAddr) {
  // TODO: Implement.
}

void *HashSetLookup(const HashSet *h, const void *elemAddr) {
  // TODO: Implement.
  return NULL;
}

void HashSetMap(HashSet *h, HashSetMapFunction mapfn, void *auxData) {
  // TODO: Implement.
}
