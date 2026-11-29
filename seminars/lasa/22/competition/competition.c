#include "competition.h"

#include <stdlib.h>
#include <stdio.h>

typedef struct{
  Competition* comp;
  Robot* x;
  Robot* y;
} FightArgs;

void* Fight(void* args) {
  FightArgs* fargs = (FightArgs*)args;

  bool res = RobotFightWith(fargs->x, fargs->y);
  Robot* winner = res ? fargs->x : fargs->y;
  pthread_mutex_lock(&fargs->comp->lock);
  fargs->comp->robots[fargs->comp->numFreeRobots++] = winner;
  fargs->comp->numAliveRobots--;
  pthread_cond_signal(&fargs->comp->cond);
  pthread_mutex_unlock(&fargs->comp->lock);

  free(fargs);
  return NULL;
}


void* Compete(void* args) {
  Competition* comp = (Competition*)args;
  while(true) {
    pthread_mutex_lock(&comp->lock);
    while(comp->numFreeRobots < 2 && 
      !(comp->numAliveRobots < 2 && comp->isStopped)) {
      pthread_cond_wait(&comp->cond, &comp->lock);
    }
    
    if(comp->isStopped && comp->numAliveRobots < 2) {
      pthread_mutex_unlock(&comp->lock);
      break;
    }

    pthread_t figthThread;
    FightArgs* fargs = malloc(sizeof(FightArgs));
    fargs->comp = comp;
    fargs->x = comp->robots[--comp->numFreeRobots];
    fargs->y = comp->robots[--comp->numFreeRobots];
    pthread_mutex_unlock(&comp->lock);
    pthread_create(&figthThread, NULL, Fight, fargs);
    pthread_detach(figthThread);
  }
  return NULL;
}


void CompetitionInit(Competition* comp) {
  comp->isStopped = false;
  comp->numAliveRobots = 0;
  comp->numFreeRobots = 0;

  pthread_cond_init(&comp->cond, NULL);
  pthread_mutex_init(&comp->lock, NULL);
}

void CompetitionStart(Competition* comp) {
  pthread_create(&comp->competitionThread, NULL, Compete, comp);
}

const Robot* CompetitionStop(Competition* comp) {
  pthread_mutex_lock(&comp->lock);
  comp->isStopped = true;
  pthread_mutex_unlock(&comp->lock);

  pthread_cond_signal(&comp->cond);
  pthread_join(comp->competitionThread, NULL);

  pthread_mutex_destroy(&comp->lock);
  pthread_cond_destroy(&comp->cond);
  return comp->numAliveRobots == 1 ? comp->robots[0] : NULL;
}

bool CompetitionAddParticipant(Competition* comp, const Robot* robot) {
  pthread_mutex_lock(&comp->lock);
  if(comp->isStopped) {
    pthread_mutex_unlock(&comp->lock);
    return false;
  }
  comp->robots[comp->numFreeRobots] = (Robot*)robot;
  comp->numFreeRobots++;
  comp->numAliveRobots++;
  pthread_mutex_unlock(&comp->lock);
  pthread_cond_signal(&comp->cond);
  return true;
}
