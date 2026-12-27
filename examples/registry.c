#include "hogshead.h"
#include <stdio.h>
int main(void)
{
    const hhd_definition_t defs[]={
        {"one_lab_bench","2.4 m",0},
        {"lecture_hall","16 one_lab_bench^2",0},
        {"college_walk","6 furlongs",0}
    };
    const hhd_registry_t registry={defs,sizeof(defs)/sizeof(defs[0])};
    hhd_conversion_t plan;
    double x;
    if(hhd_make_conversion_ex(&plan,&registry,"lecture_hall","m^2",NULL)!=HHD_OK ||
       hhd_convert(&plan,1,&x)!=HHD_OK) return 1;
    printf("Hilbert College lecture hall: %.4g m^2\n",x);
    if(hhd_make_conversion(&plan,"olympicswimmingpool","liters")!=HHD_OK ||
       hhd_convert(&plan,1,&x)!=HHD_OK) return 1;
    printf("Reference Olympic pool: %.0f liters (2 m depth)\n",x);
    return 0;
}
