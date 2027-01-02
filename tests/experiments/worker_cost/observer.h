/* Disposable diagnostic builds only; never included by production sources. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
static pthread_mutex_t diag_mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t diag_once=PTHREAD_ONCE_INIT;
static uint64_t diag_count[3],diag_total[3],diag_max[3];
static uint64_t diag_now(void)
{
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)) abort();
    return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;
}
static void diag_report(void)
{
    for(size_t i=0;i<3;i++) if(diag_count[i])
        fprintf(stderr,"WORKER_DIAG {\"component\":\"%s\",\"phase\":%zu,\"count\":%llu,\"total_ns\":%llu,\"max_ns\":%llu}\n",
            DIAG_COMPONENT,i,(unsigned long long)diag_count[i],
            (unsigned long long)diag_total[i],(unsigned long long)diag_max[i]);
}
static void diag_init(void) { if(atexit(diag_report)) abort(); }
static void diag_add(size_t phase,uint64_t elapsed)
{
    pthread_once(&diag_once,diag_init);
    pthread_mutex_lock(&diag_mutex);
    diag_count[phase]++; diag_total[phase]+=elapsed;
    if(elapsed>diag_max[phase]) diag_max[phase]=elapsed;
    pthread_mutex_unlock(&diag_mutex);
}
