#include <stdbool.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>


typedef struct{
    int i, j;
    int n, m, k;
    bool ** board;
    int * count;
    int * liveCount;
    pthread_mutex_t* lock;
    pthread_cond_t* cond;
} Cell;

void* CellLife(void* args) {
    Cell* cell = (Cell*)args;

    for(int i = 0; i < cell->k; i++) {
        bool nextState  = false;
        int liveNeighbors = 0;
        for(int r = -1; r <=1; r++) {
            for(int c = -1; c <=1; c++) {
                if((r == 0 && c == 0) ||
                   cell->i + r < 0 || cell->i + r >= cell->n || 
                   cell->j + c < 0 || cell->j + c >= cell->m) {
                    continue;
                }
                liveNeighbors += cell->board[cell->i + r][cell->j + c];
            }
        }

        if(cell->board[cell->i][cell->j] && (liveNeighbors == 2 || liveNeighbors == 3)) {
            nextState = true;
        }

        if(!cell->board[cell->i][cell->j] && liveNeighbors == 3) {
            nextState = true;
        }
        

        pthread_mutex_lock(cell->lock);
        (*cell->count)++;
        if(*cell->count == cell->n*cell->m) {
            *cell->count = 0;
            pthread_cond_broadcast(cell->cond);
        } else {
            pthread_cond_wait(cell->cond, cell->lock);
        }

        pthread_mutex_unlock(cell->lock);

        cell->board[cell->i][cell->j] = nextState;

        pthread_mutex_lock(cell->lock);
        (*cell->count)++;
        (*cell->liveCount) += nextState;

        if(*cell->count == cell->n*cell->m) {
            printf("Step %d: Live Cells: %d\n", i, *cell->liveCount);
            *cell->count = 0;
            *cell->liveCount = 0;
            pthread_cond_broadcast(cell->cond);
        } else {
            pthread_cond_wait(cell->cond, cell->lock);
        }

        pthread_mutex_unlock(cell->lock);
   
    }

    return NULL;
}


void GameOfLife(bool** board, int n, int m, int k) {
    pthread_t cellThreads[n*m];
    Cell cellArgs[n*m];

    int count =0;
    int liveCount = 0;

    pthread_mutex_t lock;
    pthread_cond_t cond;

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cond, NULL);

    for(int i = 0; i < n; i++) {
        for(int j = 0; j < m; j++) {
            cellArgs[i*m+j].board = board;
            cellArgs[i*m+j].i = i;
            cellArgs[i*m+j].j = j;
            cellArgs[i*m+j].n = n;
            cellArgs[i*m+j].m = m;
            cellArgs[i*m+j].k = k;
            cellArgs[i*m+j].count = &count;
            cellArgs[i*m+j].liveCount = &liveCount;
            cellArgs[i*m+j].lock = &lock;
            cellArgs[i*m+j].cond = &cond;
            pthread_create(&cellThreads[i*m+j], NULL, CellLife, &cellArgs[i*m+j]);
        }
    }

    for(int i =0; i < n*m; i++) {
        pthread_join(cellThreads[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond);

}
