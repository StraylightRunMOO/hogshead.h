#define HOGSHEAD_IMPLEMENTATION
#include "hogshead.h"
#define RECKON_IMPLEMENTATION
#include "reckon.h"
#include "hogshead_reckon.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
static int same(double a,double b)
{ return isnan(a)?isnan(b):(a==b && (a!=0.0 || !!signbit(a)==!!signbit(b))); }
int main(void)
{
    const char *const from[]={"smoot","degC","degF","km","degree","40 rods/hogshead"};
    const char *const to[]={"ft","degF","K","m","rad","mpg"};
    const double a[]={0.,-0.,-40.,1.,10000.,NAN,INFINITY,-INFINITY};
    double expected[8],actual[8],scratch[8];
    hhd_conversion_t p;
    rk_program rk;
    rk_instruction code[8];
    size_t i,j;
    for(i=0;i<sizeof(from)/sizeof(from[0]);i++) {
        CHECK(hhd_make_conversion(&p,from[i],to[i])==HHD_OK);
        CHECK(hhd_to_reckon(&p,&rk,code,8)==RK_OK);
        CHECK(rk.kernel==RK_KERNEL_SCALE || rk.kernel==RK_KERNEL_AFFINE);
        CHECK(hhd_convert_f64(&p,a,expected,8)==HHD_OK);
        CHECK(rk_eval_batch(&rk,RK_BACKEND_VM,a,8,1,8,scratch,8,actual,NULL)==RK_OK);
        for(j=0;j<8;j++) CHECK(same(expected[j],actual[j]));
        CHECK(rk_eval_batch(&rk,RK_BACKEND_SPECIALIZED,a,8,1,8,NULL,0,actual,NULL)==RK_OK);
        for(j=0;j<8;j++) CHECK(same(expected[j],actual[j]));
    }
    CHECK(hhd_to_reckon(&p,&rk,code,1)==RK_ERR_CAPACITY);
    puts("hogshead: reckon scalar VM and specialized backend parity OK");
    return 0;
}
