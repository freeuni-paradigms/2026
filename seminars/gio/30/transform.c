#include "transform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>


typedef struct{
  int* heights;
  int n;
  pthread_mutex_t lock;
  pthread_cond_t all_here; // the last one came
  int arrived; 
  int round;
  bool grew;
  int stages; 
} Forest;



static void WaitAll(Forest* f, void (*last)(Forest*)){
  pthread_mutex_lock(&f->lock);
  int round = f->round;
  f->arrived++;
  if(f->arrived == f->n){
    if(last != NULL) last(f);
    f->arrived = 0;
    f->round++;
    pthread_cond_broadcast(&f->all_here);
  }else{
    while(f->round == round){
      pthread_cond_wait(&f->all_here, &f->lock);
    }
  }
  pthread_mutex_unlock(&f->lock);
}

typedef struct{
  Forest* forest;
  int i;
}TreeArgs;


static void EndOfStage(Forest* f){
  f->stages++;
  f->grew = false;
}


static void* Tree(void* data){
  TreeArgs* args = data;
  Forest* f = args->forest;
  int i = args->i;

  while(true){
    int h = f->heights[i];
    if(i > 0 && f->heights[i-1] > h) h = f->heights[i - 1];
    if(i < f->n - 1 && f->heights[i+1] > h) h = f->heights[i+1];
    if(h != f->heights[i]){
      pthread_mutex_lock(&f->lock);
      f->grew = true;
      pthread_mutex_unlock(&f->lock);
    }
    WaitAll(f, NULL);
    if(!f->grew) break;
    f->heights[i] = h;
    WaitAll(f, EndOfStage);
  }
  return NULL;
}



int Transform(int* heights, int n) {
  Forest f;
  f.heights = heights;
  f.n = n;
  pthread_mutex_init(&f.lock, NULL);
  pthread_cond_init(&f.all_here, NULL);
  f.arrived = 0;
  f.round = 0;
  f.grew = false;
  f.stages = 0;

  pthread_t threads[n];
  TreeArgs args[n];

  for(int i = 0; i < n; i++){
    args[i].forest = &f;
    args[i].i = i;
    pthread_create(&threads[i], NULL, Tree, &args[i]);
  }

  for(int i = 0; i < n; i++){
    pthread_join(threads[i],  NULL);
  }
  pthread_mutex_destroy(&f.lock);
  pthread_cond_destroy(&f.all_here);
  return f.stages;
}
