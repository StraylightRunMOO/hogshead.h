#include "hogshead.h"
#include <pthread.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
enum { THREADS=4, RUNS=1000 };
typedef struct job_t { const hhd_conversion_t *shared; unsigned id; int failed; } job_t;
static void *worker(void *arg)
{
    job_t *j=arg;
    unsigned i;
    for(i=0;i<RUNS;i++) {
        hhd_conversion_t local;
        double x=(double)j->id+(double)i/100.0,a,b;
        if(hhd_make_conversion(&local,"degC","degF")!=HHD_OK ||
           hhd_convert(&local,x,&a)!=HHD_OK || hhd_convert(j->shared,x,&b)!=HHD_OK ||
           a!=b || fabs(a-(x*1.8+32.0))>1e-12) { j->failed=1; return NULL; }
    }
    return NULL;
}
int main(void)
{
    pthread_t threads[THREADS];
    job_t jobs[THREADS];
    hhd_conversion_t shared;
    unsigned i,launched=0;
    int failed=0;
    if(hhd_make_conversion(&shared,"degC","degF")!=HHD_OK) return EXIT_FAILURE;
    for(i=0;i<THREADS;i++) {
        jobs[i].shared=&shared; jobs[i].id=i; jobs[i].failed=0;
        if(pthread_create(&threads[i],NULL,worker,&jobs[i])!=0) { failed=1; break; }
        launched++;
    }
    for(i=0;i<launched;i++) {
        if(pthread_join(threads[i],NULL)!=0) failed=1;
        else if(jobs[i].failed) failed=1;
    }
    if(failed) return EXIT_FAILURE;
    puts("hogshead: concurrent parsing and immutable-plan evaluation OK");
    return EXIT_SUCCESS;
}
