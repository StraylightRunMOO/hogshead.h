#define HOGSHEAD_IMPLEMENTATION
#include "hogshead.h"
#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <string.h>
#include <math.h>
#include <locale.h>
#define CHECK(c) do { if(!(c)) { fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while(0)
static int equal(double a,double b)
{ return fabs(a-b)<=1e-12*fmax(fabs(b),DBL_MIN); }
static int near(double a,double b)
{ return fabs(a-b)<=1e-12*fmax(fabs(b),1.0); }
static double convert(const char *from,const char *to,double value)
{
    hhd_conversion_t p;
    double out;
    hhd_status s=hhd_make_conversion(&p,from,to);
    if(s!=HHD_OK) fprintf(stderr,"%s -> %s: %s\n",from,to,hhd_status_string(s));
    CHECK(s==HHD_OK);
    CHECK(hhd_convert(&p,value,&out)==HHD_OK);
    return out;
}
static void registry_tests(void)
{
    size_t i;
    hhd_unit_t u;
    hhd_status s;
    hhd_error_t e;
    for(i=0;i<hhd_builtin_count();i++) {
        const char *name=hhd_builtin_name(i);
        s=hhd_parse(NULL,name,&u,&e);
        if(s!=HHD_OK) fprintf(stderr,"builtin %s: %s at %zu\n",name,hhd_status_string(s),e.offset);
        CHECK(s==HHD_OK);
    }
    CHECK(hhd_builtin_name(hhd_builtin_count())==NULL);
    CHECK(hhd_builtin_count()>150);
    CHECK(hhd_parse(NULL,"kg m/sec2",&u,NULL)==HHD_OK);
    CHECK(u.dim.exp[HHD_MASS]==1 && u.dim.exp[HHD_LENGTH]==1 && u.dim.exp[HHD_TIME]==-2);
    CHECK(u.scale.den==1 && u.scale.num==1);
    CHECK(hhd_parse(NULL,"µm",&u,NULL)==HHD_OK && equal(u.scale.value,1e-6));
    CHECK(hhd_parse(NULL,"μm",&u,NULL)==HHD_OK && equal(u.scale.value,1e-6));
    CHECK(hhd_parse(NULL,"quectometer",&u,NULL)==HHD_OK && equal(u.scale.value,1e-30));
    CHECK(!u.scale.den); /* too small for uint64 rational metadata */
    CHECK(hhd_parse(NULL,"Kibit",&u,NULL)==HHD_OK && u.scale.num==1024 && u.scale.den==1);
    CHECK(hhd_parse(NULL,"KiB",&u,NULL)==HHD_OK && u.scale.num==8192 && u.scale.den==1);
    CHECK(hhd_parse(NULL,"Pa",&u,NULL)==HHD_OK && u.dim.exp[HHD_MASS]==1);
    CHECK(hhd_parse(NULL,"pA",&u,NULL)==HHD_OK && u.dim.exp[HHD_CURRENT]==1);
    CHECK(hhd_parse(NULL,"m",&u,NULL)==HHD_OK && u.dim.exp[HHD_LENGTH]==1);
    CHECK(hhd_parse(NULL,"M",&u,NULL)==HHD_ERR_UNKNOWN);
    CHECK(hhd_parse(NULL,"mkg",&u,NULL)==HHD_ERR_UNKNOWN);
    CHECK(hhd_parse(NULL,"Kiwatt",&u,NULL)==HHD_ERR_UNKNOWN);
    CHECK(hhd_parse(NULL,"footballfield",&u,NULL)==HHD_ERR_AMBIGUOUS);
}
static void conversion_tests(void)
{
    hhd_conversion_t p;
    double v;
    CHECK(near(convert("smoot","feet",42),234.5));
    CHECK(hhd_make_conversion(&p,"smoot","ft")==HHD_OK);
    CHECK(p.scale.num==67 && p.scale.den==12 && hhd_conversion_is_exact(&p));
    CHECK(near(convert("40 rods/hogshead","mpg",1),1.0/504.0));
    CHECK(hhd_make_conversion(&p,"40 rods/hogshead","mpg")==HHD_OK);
    CHECK(p.scale.num==1 && p.scale.den==504);
    CHECK(near(convert("2000 furlongs/fortnight","mph",1),0.744047619047619));
    CHECK(near(convert("kilowatt hours","joule",1),3600000));
    CHECK(near(convert("kg m/sec2","newton",1),1));
    CHECK(near(convert("kg*m/(s^2*m^2)","Pa",1),1));
    CHECK(near(convert("pound","kg",1),0.45359237));
    CHECK(near(convert("gallon_us","L",1),3.785411784));
    CHECK(near(convert("gallon_imperial","L",1),4.54609));
    CHECK(near(convert("nautical_mile","m",1),1852));
    CHECK(near(convert("olympicpool_volume","L",1),2500000));
    CHECK(near(convert("olympicpool","L",1),2500000));
    CHECK(near(convert("footballfield","m",1),91.44));
    CHECK(near(convert("m^2","footballfield",57600*0.09290304),1));
    CHECK(hhd_make_conversion(&p,"footballfield","olympicpool")==HHD_ERR_AMBIGUOUS);
    CHECK(near(convert("footballfield_length","m",1),91.44));
    CHECK(near(convert("footballfield_area","ft2",1),57600));
    CHECK(near(convert("cm^-2","m^-2",1),10000));
    CHECK(near(convert("1|4 gallon_us","quart_us",1),1));
    CHECK(near(convert("3nmile","m",1),5556));
    CHECK(near(convert("1e3m","m",1),1000));
    CHECK(near(convert("1.2e-3 m","mm",1),1.2));
    CHECK(near(convert("degree","rad",180),3.14159265358979323846));
    CHECK(hhd_make_conversion(&p,"deg","rad")==HHD_OK && !hhd_conversion_is_exact(&p));
    CHECK(near(convert("bit","B",8),1));
    CHECK(near(convert("MiB","B",1),1048576));
    CHECK(near(convert("degC","degF",0),32));
    CHECK(near(convert("degC","degF",100),212));
    CHECK(near(convert("degF","degC",32),0));
    CHECK(near(convert("degF","degC",212),100));
    CHECK(near(convert("degC","K",0),273.15));
    CHECK(near(convert("K","degR",273.15),491.67));
    CHECK(near(convert("delta_degC","delta_degF",1),1.8));
    CHECK(near(convert("J/delta_K","J/delta_degC",1),1));
    CHECK(hhd_make_conversion(&p,"degC","degF")==HHD_OK && hhd_conversion_is_exact(&p));
    CHECK(p.scale.num==9 && p.scale.den==5 && p.offset.num==32 && p.offset.den==1);
    {
        hhd_error_t e;
        CHECK(hhd_make_conversion_ex(&p,NULL,"no_such_unit","m",&e)==HHD_ERR_UNKNOWN);
        CHECK(e.input==HHD_INPUT_FROM);
        CHECK(hhd_make_conversion_ex(&p,NULL,"m","no_such_unit",&e)==HHD_ERR_UNKNOWN);
        CHECK(e.input==HHD_INPUT_TO);
        CHECK(hhd_make_conversion_ex(&p,NULL,"m","s",&e)==HHD_ERR_DIMENSION && !p.ready);
        CHECK(e.input==HHD_INPUT_PAIR);
    }
    CHECK(hhd_convert(&p,1.0,&v)==HHD_ERR_ARGUMENT);
    CHECK(hhd_make_conversion(&p,"degC","delta_K")==HHD_ERR_AFFINE);
    CHECK(hhd_make_conversion(&p,"rad/s","Hz")==HHD_ERR_DIMENSION);
    CHECK(hhd_make_conversion(&p,"mpg","L/km")==HHD_ERR_DIMENSION);
    CHECK(hhd_make_conversion(&p,"m/s","m/s")==HHD_OK);
    CHECK(hhd_convert(&p,-0.0,&v)==HHD_OK && signbit(v));
}
static void invalid_tests(void)
{
    hhd_unit_t u;
    hhd_dim_t a={0},b={0},out;
    hhd_error_t e;
    const char *bad[]={"","(",")","2.3.4 m","1/","m^","m^-","m^^2","m//s","kg**m","0 m","m|s","1|0 m","m^33",
                       "1e309 m","1e-999 m","K/m","m degC","degF^2"};
    size_t i;
    for(i=0;i<sizeof(bad)/sizeof(bad[0]);i++) {
        hhd_status s=hhd_parse(NULL,bad[i],&u,&e);
        if(s==HHD_OK) fprintf(stderr,"unexpected success: %s\n",bad[i]);
        CHECK(s!=HHD_OK && e.status==s && e.offset<=strlen(bad[i]));
    }
    CHECK(hhd_parse(NULL,"junks",&u,NULL)==HHD_ERR_UNKNOWN);
    a.exp[HHD_LENGTH]=INT16_MAX; b.exp[HHD_LENGTH]=1;
    CHECK(hhd_dim_mul(&a,&b,&out)==HHD_ERR_RANGE);
    a.exp[HHD_LENGTH]=INT16_MIN;
    CHECK(hhd_dim_div(&a,&b,&out)==HHD_ERR_RANGE);
    CHECK(hhd_dim_pow(&a,-1,&out)==HHD_ERR_RANGE);
    CHECK(hhd_parse(NULL,"m",&u,NULL)==HHD_OK);
    CHECK(hhd_unit_pow(&u,32,&u)==HHD_OK && u.dim.exp[HHD_LENGTH]==32);
    CHECK(hhd_unit_pow(&u,33,&u)==HHD_ERR_RANGE && u.dim.exp[HHD_LENGTH]==32);
    {
        char raw[]={'m','/','s'},nul[]={'m','\0','s'};
        char deep[2*HHD_MAX_NESTING+4];
        CHECK(hhd_parse_n(NULL,raw,sizeof(raw),&u,NULL)==HHD_OK);
        CHECK(hhd_parse_n(NULL,nul,sizeof(nul),&u,NULL)==HHD_ERR_SYNTAX);
        for(i=0;i<HHD_MAX_NESTING+1;i++) deep[i]='(';
        deep[i++]='m';
        for(;i<sizeof(deep)-1;i++) deep[i]=')';
        deep[i]='\0';
        CHECK(hhd_parse(NULL,deep,&u,NULL)==HHD_ERR_LIMIT);
        CHECK(hhd_parse_n(NULL,raw,HHD_MAX_EXPRESSION_BYTES+1,&u,NULL)==HHD_ERR_LIMIT);
    }
}
static void custom_tests(void)
{
    const hhd_definition_t defs[]={
        {"widget","2 smoot",HHD_PREFIX_DECIMAL},
        {"widget_speed","widget/hour",0},
        {"loop_a","loop_b",0},{"loop_b","loop_a",0},
        {"dupe","m",0},{"dupe","s",0},{"m","2 s",0},
        {"square_widget","widget^2",0}
    };
    const hhd_registry_t reg={defs,sizeof(defs)/sizeof(defs[0])};
    hhd_unit_t u;
    hhd_conversion_t p;
    double result;
    CHECK(hhd_make_conversion_ex(&p,&reg,"widget","feet",NULL)==HHD_OK);
    CHECK(hhd_convert(&p,1,&result)==HHD_OK && near(result,67.0/6.0));
    CHECK(hhd_parse(&reg,"kilowidget",&u,NULL)==HHD_OK);
    CHECK(near(u.scale.value,3403.6));
    CHECK(hhd_parse(&reg,"widget_speed",&u,NULL)==HHD_OK && u.dim.exp[HHD_TIME]==-1);
    CHECK(hhd_parse(&reg,"square_widget",&u,NULL)==HHD_OK && u.dim.exp[HHD_LENGTH]==2);
    CHECK(hhd_parse(&reg,"loop_a",&u,NULL)==HHD_ERR_CYCLE);
    CHECK(hhd_parse(&reg,"dupe",&u,NULL)==HHD_ERR_AMBIGUOUS);
    CHECK(hhd_parse(&reg,"m",&u,NULL)==HHD_ERR_AMBIGUOUS);
    CHECK(hhd_parse(&reg,"foot",&u,NULL)==HHD_OK && near(u.scale.value,0.3048));
    {
        const hhd_definition_t dag[]={
            {"a1","m",0},{"a2","a1*a1/a1",0},{"a3","a2*a2/a2",0},
            {"a4","a3*a3/a3",0},{"a5","a4*a4/a4",0},{"a6","a5*a5/a5",0},
            {"a7","a6*a6/a6",0},{"a8","a7*a7/a7",0},{"a9","a8*a8/a8",0},
            {"a10","a9*a9/a9",0},{"a11","a10*a10/a10",0}
        };
        const hhd_registry_t r={dag,sizeof(dag)/sizeof(dag[0])};
        CHECK(hhd_parse(&r,"a11",&u,NULL)==HHD_ERR_LIMIT);
    }
}
static uint32_t rng=UINT32_C(0x4c957f2d);
static uint32_t rand32(void) { rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng; }
static void batch_and_fuzz_tests(void)
{
    hhd_conversion_t p,q;
    double a[512],b[512],x;
    size_t i,j;
    CHECK(hhd_make_conversion(&p,"degC","degF")==HHD_OK);
    CHECK(hhd_make_conversion(&q,"degF","degC")==HHD_OK);
    for(i=0;i<512;i++) a[i]=(double)rand32()/4294967296.0*1000.0-273.15;
    CHECK(hhd_convert_f64(&p,a,b,512)==HHD_OK);
    for(i=0;i<512;i++) {
        CHECK(hhd_convert(&p,a[i],&x)==HHD_OK && x==b[i]);
    }
    CHECK(hhd_convert_f64(&q,b,b,512)==HHD_OK);
    for(i=0;i<512;i++) CHECK(near(b[i],a[i]));
    CHECK(hhd_convert_f64(&p,NULL,NULL,0)==HHD_OK);
    CHECK(hhd_convert_f64(&p,NULL,b,1)==HHD_ERR_ARGUMENT);
    for(i=0;i<20000;i++) {
        const char alphabet[]="mkgspNAB0.12^()|/* -+ef";
        char buf[48]; hhd_unit_t u;
        size_t n=rand32()%sizeof(buf);
        for(j=0;j<n;j++) buf[j]=alphabet[rand32()%(sizeof(alphabet)-1)];
        if(hhd_parse_n(NULL,buf,n,&u,NULL)==HHD_OK) {
            CHECK(isfinite(u.scale.value) && u.scale.value>0.0);
            if(u.scale.den) CHECK(u.scale.num>0);
        }
    }
}
int main(void)
{
#ifdef HOGSHEAD_USE_RADIX
    {
        hhd_unit_t unit;
        const hhd_definition_t defs[]={{"eV","m",0}};
        const hhd_registry_t reg={defs,1};
        CHECK(hhd_parse(&reg,"3eV",&unit,NULL)==HHD_OK && unit.scale.num==3);
        CHECK(hhd_parse(NULL,"0.000000000000000000125 m",&unit,NULL)==HHD_OK);
        CHECK(unit.scale.num==1 && unit.scale.den==UINT64_C(8000000000000000000));
        if(setlocale(LC_NUMERIC,"de_DE.UTF-8") || setlocale(LC_NUMERIC,"de_DE.utf8")) {
            CHECK(hhd_parse(NULL,"2.54e-2 m",&unit,NULL)==HHD_OK);
            CHECK(unit.scale.num==127 && unit.scale.den==5000);
            CHECK(setlocale(LC_NUMERIC,"C")!=NULL);
            puts("hogshead: Radix decimal-comma locale test passed");
        }
    }
#endif
    registry_tests(); conversion_tests(); invalid_tests(); custom_tests(); batch_and_fuzz_tests();
    printf("hogshead: %zu builtins; dimensional algebra, parser, conversion, registry and fuzz smoke OK\n",hhd_builtin_count());
    return 0;
}
