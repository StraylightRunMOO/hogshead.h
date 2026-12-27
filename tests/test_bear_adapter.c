#define HOGSHEAD_IMPLEMENTATION
#include "hogshead.h"
#define BEAR_IMPLEMENTATION
#include "bear.h"
#include "hogshead_bear.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
int main(void)
{
    hhd_suggestion_t suggestions[8];
    hhd_unit_t unit;
    size_t n,i;
    CHECK(hhd_parse(NULL,"m",&unit,NULL)==HHD_OK);
    n=hhd_suggest_names(NULL,"smoots",&unit.dim,2,suggestions,8);
    CHECK(n>0 && !strcmp(suggestions[0].name,"smoots") && suggestions[0].distance==0);
    n=hhd_suggest_names(NULL,"smot",&unit.dim,2,suggestions,8);
    CHECK(n>0 && !strcmp(suggestions[0].name,"smoot") && suggestions[0].distance==1);
    for(i=1;i<n;i++) CHECK(suggestions[i-1].distance<=suggestions[i].distance);
    n=hhd_suggest_names(NULL,"farenheit",NULL,2,suggestions,8);
    CHECK(n>0 && !strcmp(suggestions[0].name,"fahrenheit"));
    CHECK(hhd_suggest_names(NULL,"farenheit",&unit.dim,2,suggestions,8)==0);
    CHECK(hhd_suggest_names(NULL,"mg",NULL,2,suggestions,8)==0);
    CHECK(hhd_suggest_names(NULL,"foo/bar",NULL,2,suggestions,8)==0);
    puts("hogshead: BEAR suggestions, ranking, dimension filter and symbol safety OK");
    return 0;
}
