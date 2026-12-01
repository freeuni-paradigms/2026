#include "graph_of_life.h"
#include "node.h"

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>



typedef struct{
  pthread_mutex_t lock;
  pthread_cond_t all_here; // the last one came
  int n; // how many threads wait for each other
  int arrived; // how many are here in this round
  int round; // goes up each time the ast one comes
} Barrier;

static void BarrierInit(Barrier* b, int n){
  pthread_mutex_init(&b->lock, NULL);
  pthread_cond_init(&b->all_here, NULL);
  b->n = n;
  b->arrived = 0;
  b->round = 0;
}

static void BarrierDestroy(Barrier* b){
  pthread_mutex_destroy(&b->lock);
  pthread_cond_destroy(&b->all_here);
}


static void BarrierWait(Barrier* b, void (*last)()){
  pthread_mutex_lock(&b->lock);
  int round = b->round;
  b->arrived++;
  if(b->arrived == b->n){
    if(last != NULL) last();
    b->arrived = 0;
    b->round ++;
    pthread_cond_broadcast(&b->all_here);
  }else{
    while(b->round == round){
      pthread_cond_wait(&b->all_here, &b->lock);
    }
  }
  pthread_mutex_unlock(&b->lock);
}


/*
 * node.h: IsAlive, SetIsAlive, GetNumNeighbors, GetNeighbors, PrintAll.
 * You may need: pthread_create, pthread_join, pthread_mutex_init/lock/unlock/destroy,
 * pthread_cond_init/wait/signal/broadcast/destroy, sem_init/wait/post/destroy.
 * Change only this file.
 */

typedef struct{
  int id;
  int num_iterations;
  Barrier* barrier;
} NodeArgs;


static void* Node(void* data){
  NodeArgs* args = data;
  int k = GetNumNeighbors(args->id);
  int* neighbors = GetNeighbors(args->id);
  for(int it = 0; it < args->num_iterations; it++){
    int alive = 0;
    for(int i = 0; i < k; i++){
      alive += IsAlive(neighbors[i]);
    }
    BarrierWait(args->barrier, NULL);
    SetIsAlive(args->id, alive == 2 || alive == 3);
    BarrierWait(args->barrier, PrintAll);
  }
  return NULL;
}



void SimulateGraphOfLife(int num_nodes, int num_iterations) {
  Barrier barrier;
  BarrierInit(&barrier, num_nodes);
  pthread_t threads[num_nodes];
  NodeArgs args[num_nodes];
  for(int i = 0; i < num_nodes; i++){
    args[i].id = i;
    args[i].num_iterations = num_iterations;
    args[i].barrier = &barrier;
    pthread_create(&threads[i], NULL, Node, &args[i]);
  }
  for(int i = 0; i < num_nodes; i++){
    pthread_join(threads[i], NULL);
  }
  BarrierDestroy(&barrier);
}
