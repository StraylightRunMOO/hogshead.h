#include "hogshead.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>

int main(int argc,char **argv)
{
    const char *from="40 rods/hogshead",*to="mpg";
    double x=1.0,y;
    hhd_error_t error;
    hhd_conversion_t p;
    hhd_status s;
    if(argc!=1 && argc!=4) {
        fprintf(stderr,"usage: %s [value 'from units' 'to units']\n",argv[0]);
        return EXIT_FAILURE;
    }
    if(argc==4) {
        char *end=NULL;
        errno=0; x=strtod(argv[1],&end);
        if(end==argv[1] || *end || errno==ERANGE || !isfinite(x)) return EXIT_FAILURE;
        from=argv[2]; to=argv[3];
    }
    s=hhd_make_conversion_ex(&p,NULL,from,to,&error);
    if(s!=HHD_OK) {
        fprintf(stderr,"%s at byte %zu (%s)\n",hhd_status_string(s),error.offset,
                error.input==HHD_INPUT_FROM?"source":error.input==HHD_INPUT_TO?"target":"pair");
        return EXIT_FAILURE;
    }
    if(hhd_convert(&p,x,&y)!=HHD_OK) return EXIT_FAILURE;
    printf("%.12g [%s] = %.12g [%s] (%s scale/offset metadata)\n",
           x,from,y,to,hhd_conversion_is_exact(&p)?"exact rational":"approximate");
    return EXIT_SUCCESS;
}
