#define HOGSHEAD_IMPLEMENTATION
#include "hogshead_numberwang.h"
#include <stdio.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    hhd_conversion_t p;hhd_factor_t f;sl_ratio64 r={UINT64_MAX,1,1,{0}},v;
    CHECK(hhd_factor_from_ratio(&r,&f)==HHD_OK&&f.num==UINT64_MAX&&f.sign==-1);
    CHECK(hhd_factor_to_ratio(&f,&v)==HHD_OK&&v.numerator==r.numerator&&v.negative==1);
    CHECK(hhd_make_conversion(&p,"in","cm")==HHD_OK);
    CHECK(hhd_factor_to_ratio(&p.scale,&r)==HHD_OK&&r.numerator==127&&r.denominator==50);
    CHECK(hhd_factor_from_ratio(&r,&f)==HHD_OK&&f.value==p.scale.value);
    r.numerator=0;r.denominator=1;r.negative=1;
    CHECK(hhd_factor_from_ratio(&r,&f)==HHD_OK&&f.sign==0);
    CHECK(hhd_factor_to_ratio(&f,&v)==HHD_OK&&v.negative==0&&v.denominator==1);
    r.numerator=2;r.denominator=4;
    CHECK(hhd_factor_from_ratio(&r,&f)==HHD_ERR_ARGUMENT&&f.sign==0);
    f.den=0;CHECK(hhd_factor_to_ratio(&f,&v)==HHD_ERR_RANGE&&v.denominator==1);
    puts("Hogshead exact rational ABI passed");return 0;
}

