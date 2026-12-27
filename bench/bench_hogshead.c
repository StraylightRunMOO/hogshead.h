#include "hogshead.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>
enum { N=262144, REPS=120, PLAN_REPS=20000 };
static double input[N],output[N];
static volatile double sink;
void hhd_bench_native(const double *restrict x,double *restrict y,size_t n,double a,double b);
static double elapsed(clock_t t) { return (double)(clock()-t)/(double)CLOCKS_PER_SEC; }
static void report(const char *name,double t,size_t n)
{
    printf("%-25s %11.3f ns/item %11.2f Mitem/s\n",name,t*1e9/(double)n,(double)n/t/1e6);
}
int main(void)
{
    size_t i,j;
    hhd_conversion_t p;
    double sum=0,seconds;
    clock_t t=clock();
    printf("hogshead %d.%d.%d | %d rows x %d repetitions | clock CPU time\n",
           HHD_VERSION_MAJOR,HHD_VERSION_MINOR,HHD_VERSION_PATCH,N,REPS);
    for(j=0;j<PLAN_REPS;j++) {
        if(hhd_make_conversion(&p,"40 rods/hogshead","mpg")!=HHD_OK) return 1;
        sum+=p.scale.value;
    }
    seconds=elapsed(t); sink=sum; report("compile fuel economy",seconds,PLAN_REPS);
    if(hhd_make_conversion(&p,"degC","degF")!=HHD_OK) return 1;
    for(i=0;i<N;i++) input[i]=(double)i*0.01-100.0;
    t=clock();
    for(j=0;j<REPS;j++) {
        input[j]=(double)j*0.25;
        if(hhd_convert_f64(&p,input,output,N)!=HHD_OK) return 1;
        sum+=output[j];
    }
    seconds=elapsed(t); sink=sum;
    for(i=0;i<N;i++) if(output[i]!=input[i]*1.8+32.0) return 1;
    report("hogshead affine",seconds,(size_t)N*REPS);
    t=clock();
    for(j=0;j<REPS;j++) {
        input[j]=(double)j*0.25;
        hhd_bench_native(input,output,N,1.8,32.0); sum+=output[j];
    }
    seconds=elapsed(t); sink=sum;
    for(i=0;i<N;i++) if(output[i]!=input[i]*1.8+32.0) return 1;
    report("direct C affine",seconds,(size_t)N*REPS);
    puts("correctness: OK");
    return 0;
}
