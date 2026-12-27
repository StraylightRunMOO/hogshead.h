#include "hogshead.h"
#include <stdio.h>
int main(void)
{
    hhd_conversion_t smoots_to_ft;
    double smoots[]={1.,2.,3.,42.},feet[4];
    size_t i;
    if(hhd_make_conversion(&smoots_to_ft,"smoot","feet")!=HHD_OK ||
       hhd_convert_f64(&smoots_to_ft,smoots,feet,4)!=HHD_OK) return 1;
    for(i=0;i<4;i++) printf("%g smoots = %.12g feet\n",smoots[i],feet[i]);
    return 0;
}
