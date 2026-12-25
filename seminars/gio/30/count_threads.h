/* The Makefile reads this file before transform.c (gcc -include count_threads.h).
   Then transform.c's pthread_create calls go to tests.c, which counts the threads
   and creates them. Compiled without it (gcc *.c -pthread), the threads aren't counted. */
#ifndef COUNT_THREADS_H_
#define COUNT_THREADS_H_

#include <pthread.h>

#define COUNT_THREADS
int CountedCreate(pthread_t* thread, const pthread_attr_t* attr, void* (*start)(void*), void* arg);
#define pthread_create CountedCreate

#endif  // COUNT_THREADS_H_
