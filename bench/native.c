#include <stddef.h>
/* Direct scalar reference in its own translation unit (no LTO). */
void hhd_bench_native(const double *restrict x,double *restrict y,size_t n,double a,double b)
{
    size_t i;
    for(i=0;i<n;i++) y[i]=x[i]*a+b;
}
