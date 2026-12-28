/*
 * hogshead.h -- dimensional algebra for civilized and uncivilized units.
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 StraylightRunMOO
 *
 * Define HOGSHEAD_IMPLEMENTATION in one C99/C11 translation unit.
 * No library-managed heap allocation, mutable globals, or TLS.
 */
#ifndef HOGSHEAD_H_INCLUDED
#define HOGSHEAD_H_INCLUDED
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HHD_VERSION_MAJOR 0
#define HHD_VERSION_MINOR 1
#define HHD_VERSION_PATCH 0
#define HHD_MAX_EXPRESSION_BYTES 4096u
#define HHD_MAX_NESTING 64u
#define HHD_MAX_RESOLUTION_DEPTH 32u
#define HHD_MAX_STEPS 16384u
#define HHD_MAX_POWER 32

typedef enum hhd_status {
    HHD_OK=0, HHD_ERR_ARGUMENT, HHD_ERR_SYNTAX, HHD_ERR_UNKNOWN,
    HHD_ERR_AMBIGUOUS, HHD_ERR_DIMENSION, HHD_ERR_AFFINE,
    HHD_ERR_RANGE, HHD_ERR_CYCLE, HHD_ERR_LIMIT
} hhd_status;

typedef enum hhd_axis {
    HHD_LENGTH, HHD_MASS, HHD_TIME, HHD_CURRENT, HHD_TEMPERATURE,
    HHD_AMOUNT, HHD_LUMINOUS_INTENSITY, HHD_ANGLE, HHD_INFORMATION, HHD_NDIM
} hhd_axis;

typedef struct hhd_dim_t { int16_t exp[HHD_NDIM]; } hhd_dim_t;

/* A signed, reduced rational when den != 0, otherwise an explicitly approximate
 * value. sign is -1, 0 or 1; exact zero is 0/1 with sign 0. value is a cached
 * double approximation. No promise of correctly rounded rational conversion.
 * Rounding to double is required even for exact metadata. */
typedef struct hhd_factor_t {
    uint64_t num, den;
    int sign;
    double value;
} hhd_factor_t;

typedef enum hhd_kind_t { HHD_LINEAR, HHD_POINT } hhd_kind_t;

/* Canonical value = scale * input + offset (offset zero for LINEAR).
 * Point units cannot be multiplied, divided or exponentiated. Use delta_K,
 * delta_degC, etc. for intervals and compound units. */
typedef struct hhd_unit_t {
    hhd_dim_t dim;
    hhd_factor_t scale, offset;
    hhd_kind_t kind;
} hhd_unit_t;

enum { HHD_PREFIX_DECIMAL=1u, HHD_PREFIX_BINARY=2u };

/* Names and definitions are borrowed NUL-terminated strings, case sensitive.
 * Custom units may refer to other custom units and to builtins. Duplicate
 * names or collisions with builtins are errors when resolved. Builtin
 * definitions are isolated from custom units. The optional flags permit
 * one prefix, not repeated prefix nesting. All registry memory must remain
 * immutable and valid for a parse. No registry data retained in results. */
typedef struct hhd_definition_t {
    const char *name;
    const char *expression;
    unsigned prefix_flags;
} hhd_definition_t;
typedef struct hhd_registry_t {
    const hhd_definition_t *definitions;
    size_t count;
} hhd_registry_t;

typedef enum hhd_input_t { HHD_INPUT_EXPRESSION, HHD_INPUT_FROM, HHD_INPUT_TO, HHD_INPUT_PAIR } hhd_input_t;
typedef struct hhd_error_t {
    hhd_status status;
    size_t offset; /* byte offset in top-level expression */
    hhd_input_t input; /* which conversion argument failed */
} hhd_error_t;

/* Finalized immutable conversion plan. y = scale*x (+ offset if nonzero).
 * No references to registries, sources, or allocated memory are retained. */
typedef struct hhd_conversion_t {
    hhd_dim_t dim;
    hhd_factor_t scale, offset;
    hhd_kind_t kind;
    unsigned ready;
} hhd_conversion_t;

/* Checked dimension algebra. Outputs unchanged on error; may alias inputs. */
int hhd_dim_equal(const hhd_dim_t *a,const hhd_dim_t *b);
hhd_status hhd_dim_mul(const hhd_dim_t *a,const hhd_dim_t *b,hhd_dim_t *out);
hhd_status hhd_dim_div(const hhd_dim_t *a,const hhd_dim_t *b,hhd_dim_t *out);
hhd_status hhd_dim_pow(const hhd_dim_t *a,int power,hhd_dim_t *out);

/* Checked unit algebra; unit operands must be initialized by this API.
 * Output may alias either input. Points are rejected. Powers in [-32,32].
 * Factor overflow falls back to explicitly approximate finite doubles;
 * floating-point overflow/underflow-to-zero returns HHD_ERR_RANGE. */
hhd_status hhd_unit_mul(const hhd_unit_t *a,const hhd_unit_t *b,hhd_unit_t *out);
hhd_status hhd_unit_div(const hhd_unit_t *a,const hhd_unit_t *b,hhd_unit_t *out);
hhd_status hhd_unit_pow(const hhd_unit_t *a,int power,hhd_unit_t *out);

/* Parse a unit/positive scale expression. Registry NULL = builtins only.
 * Parsing is allocation-free, bounded by the constants above, and uses
 * the C numeric locale unless HOGSHEAD_USE_RADIX is enabled in the
 * implementation TU. Output unchanged on error; error may be NULL.
 * Byte-counted input need not terminate. Registry pointers and source
 * are borrowed during the call. Whitespace, * and / have conventional
 * multiplicative precedence; use parentheses for multi-unit denominators.
 * Exact alias lookup precedes prefix and legacy suffix-power lookup. */
hhd_status hhd_parse_n(const hhd_registry_t *registry,const char *source,
                       size_t length,hhd_unit_t *out,hhd_error_t *error);
hhd_status hhd_parse(const hhd_registry_t *registry,const char *source,
                     hhd_unit_t *out,hhd_error_t *error);

/* Inspect built-in registry names. NULL for out-of-range index.
 * Returned strings are immutable and have static lifetime. */
size_t hhd_builtin_count(void);
const char *hhd_builtin_name(size_t index);

/* Construct a reusable conversion from resolved units or text. Output
 * unchanged on error except that *out is invalidated (ready=0) if non-NULL.
 * Incompatible dimensions or point/interval mismatch are errors. Bare
 * footballfield/olympicpool references can use the other side's dimension
 * when exactly one predefined interpretation matches. */
hhd_status hhd_prepare_conversion(hhd_conversion_t *out,const hhd_unit_t *from,
                                  const hhd_unit_t *to);
hhd_status hhd_make_conversion_ex(hhd_conversion_t *out,const hhd_registry_t *registry,
                                  const char *from,const char *to,hhd_error_t *error);
hhd_status hhd_make_conversion(hhd_conversion_t *out,const char *from,const char *to);

/* Check both scale and offset for exact rational metadata. */
int hhd_conversion_is_exact(const hhd_conversion_t *plan);

/* Apply immutable plan. No allocation or parsing. Numeric exceptional values
 * follow C/IEC 60559 floating-point behavior, not status errors.
 * Batch supports exactly in-place or disjoint arrays only, with count doubles.
 * All pointers have ordinary C alignment. Concurrent calls may share a plan
 * if outputs are disjoint. Output unchanged on status errors. */
hhd_status hhd_convert(const hhd_conversion_t *plan,double value,double *out);
hhd_status hhd_convert_f64(const hhd_conversion_t *plan,const double *input,
                           double *output,size_t count);

const char *hhd_status_string(hhd_status status);

#ifdef __cplusplus
}
#endif
#endif /* HOGSHEAD_H_INCLUDED */

#if defined(HOGSHEAD_IMPLEMENTATION) && !defined(HOGSHEAD_IMPLEMENTATION_INCLUDED)
#define HOGSHEAD_IMPLEMENTATION_INCLUDED

#include <math.h>
#ifdef HOGSHEAD_USE_RADIX
#include "radix_units.h"
#endif
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifdef __cplusplus
extern "C" {
#endif

static uint64_t hhd_gcd_(uint64_t a,uint64_t b)
{
    while(b) { uint64_t r=a%b; a=b; b=r; }
    return a;
}
static int hhd_umul_(uint64_t a,uint64_t b,uint64_t *out)
{
    if(b && a>UINT64_MAX/b) return 0;
    *out=a*b; return 1;
}
static hhd_factor_t hhd_rational_(uint64_t n,uint64_t d,int sign)
{
    hhd_factor_t r;
    uint64_t g;
    if(!n) { r.num=0; r.den=1; r.sign=0; r.value=0.0; return r; }
    g=hhd_gcd_(n,d);
    r.num=n/g; r.den=d/g; r.sign=sign<0?-1:1;
    r.value=(double)r.num/(double)r.den;
    if(r.sign<0) r.value=-r.value;
    return r;
}
static hhd_factor_t hhd_approx_(double x)
{
    hhd_factor_t r;
    r.num=0; r.den=0; r.sign=(x>0.0)-(x<0.0); r.value=x; return r;
}
static int hhd_factor_good_(const hhd_factor_t *f)
{
    return f && isfinite(f->value) &&
        (f->sign==(f->value>0.0)-(f->value<0.0)) &&
        (!f->den || ((f->num==0)==(f->sign==0)));
}
static hhd_status hhd_factor_mul_(hhd_factor_t a,hhd_factor_t b,hhd_factor_t *out)
{
    uint64_t g1,g2,n,d;
    double x;
    if(!a.sign || !b.sign) {
        *out=(!a.sign && !a.den) || (!b.sign && !b.den)
             ?hhd_approx_(0.0):hhd_rational_(0,1,0);
        return HHD_OK;
    }
    if(a.den && b.den) {
        g1=hhd_gcd_(a.num,b.den); g2=hhd_gcd_(b.num,a.den);
        if(hhd_umul_(a.num/g1,b.num/g2,&n) && hhd_umul_(a.den/g2,b.den/g1,&d)) {
            *out=hhd_rational_(n,d,a.sign*b.sign); return HHD_OK;
        }
    }
    x=a.value*b.value;
    if(!isfinite(x) || x==0.0) return HHD_ERR_RANGE;
    *out=hhd_approx_(x); return HHD_OK;
}
static hhd_status hhd_factor_div_(hhd_factor_t a,hhd_factor_t b,hhd_factor_t *out)
{
    uint64_t g1,g2,n,d;
    double x;
    if(!b.sign) return HHD_ERR_RANGE;
    if(!a.sign) { *out=a; return HHD_OK; }
    if(a.den && b.den) {
        g1=hhd_gcd_(a.num,b.num); g2=hhd_gcd_(b.den,a.den);
        if(hhd_umul_(a.num/g1,b.den/g2,&n) && hhd_umul_(a.den/g2,b.num/g1,&d)) {
            *out=hhd_rational_(n,d,a.sign*b.sign); return HHD_OK;
        }
    }
    x=a.value/b.value;
    if(!isfinite(x) || x==0.0) return HHD_ERR_RANGE;
    *out=hhd_approx_(x); return HHD_OK;
}
static hhd_factor_t hhd_neg_(hhd_factor_t a)
{
    a.sign=-a.sign; a.value=-a.value; return a;
}
static hhd_status hhd_factor_add_(hhd_factor_t a,hhd_factor_t b,hhd_factor_t *out)
{
    uint64_t g,n1,n2,d,n;
    int sign;
    double x;
    if(!a.sign) { *out=a.den?b:hhd_approx_(b.value); return HHD_OK; }
    if(!b.sign) { *out=b.den?a:hhd_approx_(a.value); return HHD_OK; }
    if(a.den && b.den) {
        g=hhd_gcd_(a.den,b.den);
        if(hhd_umul_(a.num,b.den/g,&n1) && hhd_umul_(b.num,a.den/g,&n2) &&
           hhd_umul_(a.den,b.den/g,&d)) {
            if(a.sign!=b.sign) {
                sign=n1>=n2?a.sign:b.sign; n=n1>=n2?n1-n2:n2-n1;
                *out=hhd_rational_(n,d,sign); return HHD_OK;
            }
            if(n1<=UINT64_MAX-n2) { *out=hhd_rational_(n1+n2,d,a.sign); return HHD_OK; }
        }
    }
    x=a.value+b.value;
    if(!isfinite(x)) return HHD_ERR_RANGE;
    *out=hhd_approx_(x); return HHD_OK;
}
static hhd_status hhd_factor_pow_(hhd_factor_t a,int exponent,hhd_factor_t *out)
{
    hhd_factor_t r=hhd_rational_(1,1,1);
    unsigned k=(unsigned)(exponent<0?-exponent:exponent);
    hhd_status s;
    if(exponent<0) {
        s=hhd_factor_div_(r,a,&a); if(s!=HHD_OK) return s;
    }
    while(k) {
        if(k&1u) { s=hhd_factor_mul_(r,a,&r); if(s!=HHD_OK) return s; }
        k>>=1;
        if(k) { s=hhd_factor_mul_(a,a,&a); if(s!=HHD_OK) return s; }
    }
    *out=r; return HHD_OK;
}

int hhd_dim_equal(const hhd_dim_t *a,const hhd_dim_t *b)
{
    size_t i;
    if(!a || !b) return 0;
    for(i=0;i<HHD_NDIM;i++) if(a->exp[i]!=b->exp[i]) return 0;
    return 1;
}
static hhd_status hhd_dim_combine_(const hhd_dim_t *a,const hhd_dim_t *b,
                                    int sign,hhd_dim_t *out)
{
    hhd_dim_t r;
    size_t i;
    if(!a || !b || !out) return HHD_ERR_ARGUMENT;
    for(i=0;i<HHD_NDIM;i++) {
        int32_t e=(int32_t)a->exp[i]+(int32_t)b->exp[i]*sign;
        if(e<INT16_MIN || e>INT16_MAX) return HHD_ERR_RANGE;
        r.exp[i]=(int16_t)e;
    }
    *out=r; return HHD_OK;
}
hhd_status hhd_dim_mul(const hhd_dim_t *a,const hhd_dim_t *b,hhd_dim_t *out)
{ return hhd_dim_combine_(a,b,1,out); }
hhd_status hhd_dim_div(const hhd_dim_t *a,const hhd_dim_t *b,hhd_dim_t *out)
{ return hhd_dim_combine_(a,b,-1,out); }
hhd_status hhd_dim_pow(const hhd_dim_t *a,int power,hhd_dim_t *out)
{
    size_t i;
    hhd_dim_t r;
    if(!a || !out) return HHD_ERR_ARGUMENT;
    for(i=0;i<HHD_NDIM;i++) {
        int64_t e;
        if(!a->exp[i]) { r.exp[i]=0; continue; }
        if(power>32768 || power<-32768) return HHD_ERR_RANGE;
        e=(int64_t)a->exp[i]*(int64_t)power;
        if(e<INT16_MIN || e>INT16_MAX) return HHD_ERR_RANGE;
        r.exp[i]=(int16_t)e;
    }
    *out=r; return HHD_OK;
}
static hhd_unit_t hhd_identity_(void)
{
    hhd_unit_t u={0};
    u.scale=hhd_rational_(1,1,1); u.offset=hhd_rational_(0,1,0);
    u.kind=HHD_LINEAR; return u;
}
static int hhd_unit_good_(const hhd_unit_t *u)
{
    return u && (u->kind==HHD_LINEAR || u->kind==HHD_POINT) &&
        hhd_factor_good_(&u->scale) && u->scale.sign>0 &&
        hhd_factor_good_(&u->offset) &&
        (u->kind==HHD_POINT || u->offset.sign==0);
}
static hhd_status hhd_unit_combine_(const hhd_unit_t *a,const hhd_unit_t *b,
                                     int sign,hhd_unit_t *out)
{
    hhd_unit_t r=hhd_identity_();
    hhd_status s;
    if(!out || !hhd_unit_good_(a) || !hhd_unit_good_(b)) return HHD_ERR_ARGUMENT;
    if(a->kind==HHD_POINT || b->kind==HHD_POINT) return HHD_ERR_AFFINE;
    s=hhd_dim_combine_(&a->dim,&b->dim,sign,&r.dim);
    if(s!=HHD_OK) return s;
    s=sign==1?hhd_factor_mul_(a->scale,b->scale,&r.scale)
             :hhd_factor_div_(a->scale,b->scale,&r.scale);
    if(s!=HHD_OK) return s;
    *out=r; return HHD_OK;
}
hhd_status hhd_unit_mul(const hhd_unit_t *a,const hhd_unit_t *b,hhd_unit_t *out)
{ return hhd_unit_combine_(a,b,1,out); }
hhd_status hhd_unit_div(const hhd_unit_t *a,const hhd_unit_t *b,hhd_unit_t *out)
{ return hhd_unit_combine_(a,b,-1,out); }
hhd_status hhd_unit_pow(const hhd_unit_t *a,int power,hhd_unit_t *out)
{
    hhd_unit_t r=hhd_identity_();
    hhd_status s;
    if(!out || !hhd_unit_good_(a)) return HHD_ERR_ARGUMENT;
    if(a->kind==HHD_POINT) return HHD_ERR_AFFINE;
    if(power<-HHD_MAX_POWER || power>HHD_MAX_POWER) return HHD_ERR_RANGE;
    s=hhd_dim_pow(&a->dim,power,&r.dim); if(s!=HHD_OK) return s;
    s=hhd_factor_pow_(a->scale,power,&r.scale); if(s!=HHD_OK) return s;
    *out=r; return HHD_OK;
}

/* Builtins: explicit aliases, never case-fold scientific symbols. Historic
 * definitions with competing meanings are intentionally qualified. */
#define HD(name,expr) {name,expr,0u}
#define HP(name,expr) {name,expr,HHD_PREFIX_DECIMAL}
#define HB(name,expr) {name,expr,HHD_PREFIX_DECIMAL|HHD_PREFIX_BINARY}
static const hhd_definition_t hhd_defs_[]={
    HP("meter","m"),HP("metre","m"),HD("meters","m"),HD("metres","m"),
    HD("kilogram","kg"),HD("kilograms","kg"),HP("g","1|1000 kg"),
    HP("gram","g"),HD("grams","g"),HP("sec","s"),HP("second","s"),
    HD("seconds","s"),HD("min","60 s"),HD("minute","min"),HD("minutes","min"),
    HD("hr","3600 s"),HD("h","hr"),HD("hour","hr"),HD("hours","hr"),
    HD("day","24 hr"),HD("days","day"),HD("week","7 day"),HD("weeks","week"),
    HD("fortnight","14 day"),HD("fortnights","fortnight"),
    HD("year_julian","365.25 day"),HD("yr_julian","year_julian"),
    HP("ampere","A"),HP("amp","A"),HD("amperes","A"),
    HP("mole","mol"),HD("moles","mol"),HP("candela","cd"),
    HP("radian","rad"),HD("radians","rad"),HP("sr","rad^2"),
    HD("steradian","sr"),HD("steradians","sr"),HD("degree","pi rad/180"),
    HD("degrees","degree"),HD("deg","degree"),HD("arcmin","degree/60"),
    HD("arcsec","arcmin/60"),HD("turn","2 pi rad"),HD("revolution","turn"),
    HD("rpm","turn/min"),HD("kelvin","K"),HD("kelvins","K"),
    HD("celsius","degC"),HD("fahrenheit","degF"),HD("rankine","degR"),
    HD("delta_degC","delta_K"),HD("delta_degF","5|9 delta_K"),
    HD("delta_degR","delta_degF"),
    HP("Hz","1/s"),HP("hertz","Hz"),HD("hz","Hz"),
    HP("N","kg m/s^2"),HP("newton","N"),HD("newtons","N"),
    HP("Pa","N/m^2"),HP("pascal","Pa"),HD("pascals","Pa"),
    HP("J","N m"),HP("joule","J"),HD("joules","J"),
    HP("W","J/s"),HP("watt","W"),HD("watts","W"),
    HP("C","A s"),HP("coulomb","C"),HP("V","W/A"),HP("volt","V"),
    HP("ohm","V/A"),HP("S","1/ohm"),HP("siemens","S"),
    HP("F","C/V"),HP("farad","F"),HP("Wb","V s"),HP("weber","Wb"),
    HP("T","Wb/m^2"),HP("tesla","T"),HP("H","Wb/A"),HP("henry","H"),
    HP("lm","cd sr"),HP("lumen","lm"),HP("lx","lm/m^2"),HP("lux","lx"),
    HP("L","1|1000 m^3"),HP("l","L"),HP("liter","L"),HP("litre","L"),
    HD("liters","L"),HD("litres","L"),HD("cc","cm^3"),
    HD("inch","127|5000 m"),HD("in","inch"),HD("inches","inch"),
    HD("foot","12 inch"),HD("ft","foot"),HD("feet","foot"),
    HD("yard","3 foot"),HD("yd","yard"),HD("yards","yard"),
    HD("mile","5280 ft"),HD("mi","mile"),HD("miles","mile"),
    HD("rod","16.5 ft"),HD("rods","rod"),HD("rd","rod"),
    HD("chain","66 ft"),HD("furlong","660 ft"),HD("furlongs","furlong"),
    HD("fathom","6 ft"),HD("nautical_mile","1852 m"),HD("nmile","nautical_mile"),
    HD("knot","nmile/hr"),HD("knots","knot"),HD("mph","mile/hr"),
    HD("kph","km/hr"),HD("acre","43560 ft^2"),HD("acres","acre"),
    HD("hectare","10000 m^2"),HD("ha","hectare"),
    HD("pound","45359237|100000000 kg"),HD("lb","pound"),HD("pounds","pound"),
    HD("ounce","lb/16"),HD("oz","ounce"),HD("ounces","ounce"),
    HD("grain","lb/7000"),HD("stone","14 lb"),HD("short_ton","2000 lb"),
    HD("long_ton","2240 lb"),HD("tonne","1000 kg"),HD("metric_ton","tonne"),
    HD("standard_gravity","9.80665 m/s^2"),HD("lbf","lb standard_gravity"),
    HD("psi","lbf/in^2"),HD("bar","100000 Pa"),HD("atm","101325 Pa"),
    HD("gallon_us","231 in^3"),HD("us_gallon","gallon_us"),
    HD("gallon","gallon_us"),HD("gal","gallon_us"),HD("gallons","gallon_us"),
    HD("gallon_imperial","4.54609 L"),HD("imperial_gallon","gallon_imperial"),
    HD("quart_us","gallon_us/4"),HD("pint_us","quart_us/2"),
    HD("cup_us","pint_us/2"),HD("floz_us","gallon_us/128"),
    HD("tablespoon_us","floz_us/2"),HD("teaspoon_us","tablespoon_us/3"),
    HD("hogshead_us","63 gallon_us"),HD("hogshead","hogshead_us"),
    HD("hogsheads","hogshead_us"),HD("barrel_oil","42 gallon_us"),
    HD("mpg","mile/gallon_us"),HD("mpg_imperial","mile/gallon_imperial"),
    HP("cal_th","4.184 J"),HD("kcal","1000 cal_th"),HD("food_calorie","kcal"),
    HB("byte","8 bit"),HB("B","byte"),HD("bytes","byte"),
    HD("bps","bit/s"),HD("percent","1|100"),HD("%","percent"),
    HD("dozen","12"),HD("bakersdozen","13"),
    /* Reference quantities are explicitly conventional, not measurements. */
    HD("smoot","67 inch"),HD("smoots","smoot"),
    HD("footballfield_length","100 yd"),
    HD("footballfield_area","120 yd * 160 ft"),
    HD("americanfootballfield_length","footballfield_length"),
    HD("americanfootballfield_area","footballfield_area"),
    HD("olympicpool_length","50 m"),HD("olympicpool_area","50 m * 25 m"),
    HD("olympicpool_volume","50 m * 25 m * 2 m"),
    HD("olympicswimmingpool_length","olympicpool_length"),
    HD("olympicswimmingpool_area","olympicpool_area"),
    HD("olympicswimmingpool_volume","olympicpool_volume")
};
#undef HD
#undef HP
#undef HB

typedef struct hhd_base_ {
    const char *name; int axis; unsigned flags; int special;
} hhd_base_;
static const hhd_base_ hhd_bases_[]={
    {"m",HHD_LENGTH,HHD_PREFIX_DECIMAL,0},
    {"kg",HHD_MASS,0,0},{"s",HHD_TIME,HHD_PREFIX_DECIMAL,0},
    {"A",HHD_CURRENT,HHD_PREFIX_DECIMAL,0},{"K",HHD_TEMPERATURE,0,1},
    {"mol",HHD_AMOUNT,HHD_PREFIX_DECIMAL,0},{"cd",HHD_LUMINOUS_INTENSITY,HHD_PREFIX_DECIMAL,0},
    {"rad",HHD_ANGLE,HHD_PREFIX_DECIMAL,0},{"bit",HHD_INFORMATION,HHD_PREFIX_DECIMAL|HHD_PREFIX_BINARY,0},
    {"delta_K",HHD_TEMPERATURE,HHD_PREFIX_DECIMAL,0},
    {"degC",HHD_TEMPERATURE,0,2},{"degF",HHD_TEMPERATURE,0,3},
    {"degR",HHD_TEMPERATURE,0,4},{"pi",-1,0,5}
};
#define HHD_NBASE_ (sizeof(hhd_bases_)/sizeof(hhd_bases_[0]))
#define HHD_NDEF_ (sizeof(hhd_defs_)/sizeof(hhd_defs_[0]))
size_t hhd_builtin_count(void) { return HHD_NBASE_+HHD_NDEF_; }
const char *hhd_builtin_name(size_t i)
{
    if(i<HHD_NBASE_) return hhd_bases_[i].name;
    i-=HHD_NBASE_;
    return i<HHD_NDEF_?hhd_defs_[i].name:NULL;
}
static hhd_unit_t hhd_base_unit_(const hhd_base_ *b)
{
    hhd_unit_t u=hhd_identity_();
    if(b->axis>=0) u.dim.exp[b->axis]=1;
    if(b->special>=1 && b->special<=4) u.kind=HHD_POINT;
    if(b->special==2) u.offset=hhd_rational_(27315,100,1);
    if(b->special==3) {
        u.scale=hhd_rational_(5,9,1); u.offset=hhd_rational_(45967,180,1);
    }
    if(b->special==4) u.scale=hhd_rational_(5,9,1);
    if(b->special==5) u.scale=hhd_approx_(3.1415926535897932384626433832795);
    return u;
}
typedef struct hhd_prefix_ { const char *name; int exponent; unsigned flag; } hhd_prefix_;
/* Word forms and symbol forms, longest matching candidates considered first
 * (except unrelated names). Decimal exponent range includes 2022 prefixes. */
static const hhd_prefix_ hhd_prefixes_[]={
    {"quetta",30,1},{"ronna",27,1},{"yotta",24,1},{"zetta",21,1},{"exa",18,1},
    {"peta",15,1},{"tera",12,1},{"giga",9,1},{"mega",6,1},{"kilo",3,1},
    {"hecto",2,1},{"deca",1,1},{"deka",1,1},{"deci",-1,1},{"centi",-2,1},
    {"milli",-3,1},{"micro",-6,1},{"nano",-9,1},{"pico",-12,1},{"femto",-15,1},
    {"atto",-18,1},{"zepto",-21,1},{"yocto",-24,1},{"ronto",-27,1},{"quecto",-30,1},
    {"Ki",10,2},{"Mi",20,2},{"Gi",30,2},{"Ti",40,2},{"Pi",50,2},{"Ei",60,2},
    {"Zi",70,2},{"Yi",80,2},{"da",1,1},{"Q",30,1},{"R",27,1},{"Y",24,1},
    {"Z",21,1},{"E",18,1},{"P",15,1},{"T",12,1},{"G",9,1},{"M",6,1},
    {"k",3,1},{"h",2,1},{"d",-1,1},{"c",-2,1},{"m",-3,1},
    {"u",-6,1},{"µ",-6,1},{"μ",-6,1},{"n",-9,1},{"p",-12,1},{"f",-15,1},
    {"a",-18,1},{"z",-21,1},{"y",-24,1},{"r",-27,1},{"q",-30,1}
};
static hhd_status hhd_prefix_factor_(const hhd_prefix_ *p,hhd_factor_t *out)
{
    if(p->flag==HHD_PREFIX_BINARY) {
        if(p->exponent<64) *out=hhd_rational_(UINT64_C(1)<<p->exponent,1,1);
        else *out=hhd_approx_(ldexp(1.0,p->exponent));
        return HHD_OK;
    }
    return hhd_factor_pow_(hhd_rational_(10,1,1),p->exponent,out);
}
static size_t hhd_text_len_(const char *s)
{
    size_t n=0;
    while(n<=HHD_MAX_EXPRESSION_BYTES && s[n]) n++;
    return n;
}
static int hhd_name_eq_(const char *name,const char *s,size_t n)
{ return name && strlen(name)==n && memcmp(name,s,n)==0; }

typedef struct hhd_lookup_ {
    const hhd_base_ *base;
    const hhd_definition_t *def;
    unsigned flags,custom;
} hhd_lookup_;

static hhd_status hhd_find_(const hhd_registry_t *registry,const char *s,size_t n,
                            hhd_lookup_ *out)
{
    size_t i;
    hhd_lookup_ r={0};
    for(i=0;i<HHD_NBASE_;i++) if(hhd_name_eq_(hhd_bases_[i].name,s,n)) {
        r.base=&hhd_bases_[i]; r.flags=r.base->flags; break;
    }
    for(i=0;i<HHD_NDEF_;i++) if(hhd_name_eq_(hhd_defs_[i].name,s,n)) {
        if(r.base || r.def) return HHD_ERR_AMBIGUOUS;
        r.def=&hhd_defs_[i]; r.flags=r.def->prefix_flags; break;
    }
    if(registry) for(i=0;i<registry->count;i++) {
        const hhd_definition_t *d=&registry->definitions[i];
        if(hhd_name_eq_(d->name,s,n)) {
            if(r.base || r.def) return HHD_ERR_AMBIGUOUS;
            r.def=d; r.flags=d->prefix_flags; r.custom=1;
        }
    }
    if(!r.base && !r.def) return HHD_ERR_UNKNOWN;
    *out=r; return HHD_OK;
}

typedef struct hhd_context_ {
    const hhd_definition_t *chain[HHD_MAX_RESOLUTION_DEPTH];
    unsigned depth,steps,nesting;
} hhd_context_;
typedef struct hhd_parser_ {
    hhd_context_ *ctx;
    const hhd_registry_t *registry;
    const char *src;
    size_t len,pos,where;
    hhd_status status;
} hhd_parser_;

static hhd_status hhd_parse_inner_(hhd_context_ *ctx,const hhd_registry_t *registry,
                                   const char *src,size_t len,hhd_unit_t *out,
                                   hhd_error_t *error);
static hhd_status hhd_resolve_(hhd_context_ *ctx,const hhd_registry_t *registry,
                                const hhd_lookup_ *l,hhd_unit_t *out)
{
    unsigned i;
    size_t n;
    hhd_status s;
    if(l->base) { *out=hhd_base_unit_(l->base); return HHD_OK; }
    if(!l->def->expression ||
       (l->flags & ~(unsigned)(HHD_PREFIX_DECIMAL|HHD_PREFIX_BINARY))) return HHD_ERR_ARGUMENT;
    if(ctx->depth>=HHD_MAX_RESOLUTION_DEPTH || ctx->nesting>=HHD_MAX_NESTING) return HHD_ERR_LIMIT;
    for(i=0;i<ctx->depth;i++) if(ctx->chain[i]==l->def) return HHD_ERR_CYCLE;
    n=hhd_text_len_(l->def->expression);
    if(n>HHD_MAX_EXPRESSION_BYTES) return HHD_ERR_LIMIT;
    ctx->chain[ctx->depth++]=l->def; ctx->nesting++;
    s=hhd_parse_inner_(ctx,l->custom?registry:NULL,l->def->expression,n,out,NULL);
    ctx->depth--; ctx->nesting--;
    return s;
}

static hhd_status hhd_named_(hhd_context_ *ctx,const hhd_registry_t *registry,
                              const char *str,size_t n,hhd_unit_t *out)
{
    hhd_lookup_ l;
    hhd_status s=hhd_find_(registry,str,n,&l);
    size_t i;
    if(s==HHD_ERR_UNKNOWN &&
       (hhd_name_eq_("footballfield",str,n) ||
        hhd_name_eq_("americanfootballfield",str,n) ||
        hhd_name_eq_("olympicpool",str,n) ||
        hhd_name_eq_("olympicswimmingpool",str,n))) return HHD_ERR_AMBIGUOUS;
    if(s==HHD_OK) return hhd_resolve_(ctx,registry,&l,out);
    if(s!=HHD_ERR_UNKNOWN) return s;
    for(i=0;i<sizeof(hhd_prefixes_)/sizeof(hhd_prefixes_[0]);i++) {
        const hhd_prefix_ *p=&hhd_prefixes_[i];
        size_t len=strlen(p->name);
        hhd_unit_t u;
        hhd_factor_t f;
        if(len>=n || memcmp(p->name,str,len)!=0) continue;
        s=hhd_find_(registry,str+len,n-len,&l);
        if(s==HHD_ERR_UNKNOWN) continue;
        if(s!=HHD_OK) return s;
        if(!(l.flags&p->flag)) continue;
        s=hhd_resolve_(ctx,registry,&l,&u); if(s!=HHD_OK) return s;
        if(u.kind==HHD_POINT) return HHD_ERR_AFFINE;
        s=hhd_prefix_factor_(p,&f); if(s!=HHD_OK) return s;
        s=hhd_factor_mul_(u.scale,f,&u.scale); if(s!=HHD_OK) return s;
        *out=u; return HHD_OK;
    }
    return HHD_ERR_UNKNOWN;
}
static int hhd_digit_(char c) { return c>='0' && c<='9'; }
static int hhd_alpha_(char c)
{
    return (c>='a' && c<='z') || (c>='A' && c<='Z') ||
           c=='_' || c=='%' || (unsigned char)c>=128u;
}
static char hhd_peek_(const hhd_parser_ *p)
{ return p->pos<p->len?p->src[p->pos]:'\0'; }
static void hhd_space_(hhd_parser_ *p)
{
    while(p->pos<p->len) {
        char c=p->src[p->pos];
        if(c!=' ' && c!='\t' && c!='\n' && c!='\r' && c!='\v' && c!='\f') break;
        p->pos++;
    }
}
static hhd_status hhd_fail_(hhd_parser_ *p,hhd_status s,size_t where)
{
    if(p->status==HHD_OK) { p->status=s; p->where=where; }
    return s;
}

/* Decimal literal: exact uint64 ratio if representable, otherwise strtod.
 * strtod used only on a lexically validated decimal, and must consume all.
 * A range-limited exponent keeps decimal-to-rational operations bounded. */
#ifdef HOGSHEAD_USE_RADIX
static hhd_status hhd_number_(hhd_parser_ *p,hhd_factor_t *out)
{
    size_t start=p->pos;
    radix_decimal d;
    radix_ratio q;
    radix_status rs;
    double value;
    /* Unit adjacency is language syntax: "3eV" is three electronvolts. */
    rs=radix_scan_unit_prefix(p->src+start,p->len-start,&d);
    if(rs!=RADIX_OK) return hhd_fail_(p,rs==RADIX_LIMIT?HHD_ERR_LIMIT:HHD_ERR_SYNTAX,start);
    if(d.length>=128u) return hhd_fail_(p,HHD_ERR_LIMIT,start);
    p->pos+=d.length;
    rs=radix_decimal_f64(&d,&value);
    if(rs!=RADIX_OK || value<=0.0) return hhd_fail_(p,HHD_ERR_RANGE,start);
    rs=radix_decimal_ratio(&d,&q);
    if(rs==RADIX_OK) {
        *out=hhd_rational_(q.numerator,q.denominator,1);
    } else if(rs==RADIX_LIMIT) {
        *out=hhd_approx_(value);
    } else return hhd_fail_(p,HHD_ERR_SYNTAX,start);
    return HHD_OK;
}
#else
static hhd_status hhd_number_(hhd_parser_ *p,hhd_factor_t *out)
{
    char buf[128],*end=NULL;
    size_t start=p->pos, digits=0, fractional=0, n, i;
    uint64_t numerator=0,denominator=1;
    int exact=1,dot=0,exponent=0,esign=1;
    double value;
    while(hhd_digit_(hhd_peek_(p)) || (!dot && hhd_peek_(p)=='.')) {
        char c=hhd_peek_(p); p->pos++;
        if(c=='.') { dot=1; continue; }
        digits++; if(dot) fractional++;
        if(exact && numerator<=(UINT64_MAX-(unsigned)(c-'0'))/10u)
            numerator=numerator*10u+(unsigned)(c-'0');
        else exact=0;
    }
    if(!digits) return hhd_fail_(p,HHD_ERR_SYNTAX,start);
    if(hhd_peek_(p)=='e' || hhd_peek_(p)=='E') {
        size_t j=p->pos+1;
        if(j<p->len && (p->src[j]=='+' || p->src[j]=='-')) j++;
        if(j<p->len && hhd_digit_(p->src[j])) {
            p->pos++;
            if(hhd_peek_(p)=='+' || hhd_peek_(p)=='-') {
                if(hhd_peek_(p)=='-') esign=-1;
                p->pos++;
            }
            while(hhd_digit_(hhd_peek_(p))) {
                if(exponent<1000) exponent=exponent*10+(hhd_peek_(p)-'0');
                p->pos++;
            }
            exponent*=esign;
        }
    }
    n=p->pos-start;
    if(n>=sizeof(buf)) return hhd_fail_(p,HHD_ERR_LIMIT,start);
    memcpy(buf,p->src+start,n); buf[n]='\0';
    errno=0; value=strtod(buf,&end);
    if(end!=buf+n) return hhd_fail_(p,HHD_ERR_SYNTAX,start);
    if(!isfinite(value) || value<=0.0) return hhd_fail_(p,HHD_ERR_RANGE,start);
    exponent-=(int)fractional;
    if(exact) {
        while(exponent<0 && numerator%10u==0) { numerator/=10u; exponent++; }
        if(exponent>=-19 && exponent<=19) {
            if(exponent<0) {
                for(i=0;i<(size_t)(-exponent);i++) denominator*=10u;
            } else for(i=0;i<(size_t)exponent;i++) {
                if(!hhd_umul_(numerator,10u,&numerator)) { exact=0; break; }
            }
            if(exact) { *out=hhd_rational_(numerator,denominator,1); return HHD_OK; }
        }
    }
    *out=hhd_approx_(value); return HHD_OK;
}
#endif

static hhd_status hhd_expr_(hhd_parser_ *p,unsigned depth,hhd_unit_t *out);
static hhd_status hhd_atom_(hhd_parser_ *p,unsigned depth,hhd_unit_t *out)
{
    hhd_unit_t u=hhd_identity_();
    hhd_status s;
    char c;
    size_t start,n,save;
    if(depth>=HHD_MAX_NESTING || p->ctx->nesting>=HHD_MAX_NESTING || p->ctx->steps>=HHD_MAX_STEPS)
        return hhd_fail_(p,HHD_ERR_LIMIT,p->pos);
    p->ctx->steps++;
    hhd_space_(p); start=p->pos; c=hhd_peek_(p);
    if(c=='(') {
        p->pos++; p->ctx->nesting++;
        s=hhd_expr_(p,depth+1,&u); p->ctx->nesting--; if(s!=HHD_OK) return s;
        hhd_space_(p);
        if(hhd_peek_(p)!=')') return hhd_fail_(p,HHD_ERR_SYNTAX,p->pos);
        p->pos++;
    } else if(hhd_digit_(c) || c=='.') {
        hhd_factor_t f;
        s=hhd_number_(p,&u.scale); if(s!=HHD_OK) return s;
        save=p->pos; hhd_space_(p);
        if(hhd_peek_(p)=='|') {
            p->pos++; hhd_space_(p);
            s=hhd_number_(p,&f); if(s!=HHD_OK) return s;
            s=hhd_factor_div_(u.scale,f,&u.scale); if(s!=HHD_OK) return hhd_fail_(p,s,start);
        } else p->pos=save;
    } else if(hhd_alpha_(c)) {
        do { p->pos++; } while(hhd_alpha_(hhd_peek_(p)) || hhd_digit_(hhd_peek_(p)));
        n=p->pos-start;
        s=hhd_named_(p->ctx,p->registry,p->src+start,n,&u);
        if(s==HHD_ERR_UNKNOWN) {
            size_t k=n;
            while(k && hhd_digit_(p->src[start+k-1])) k--;
            if(k && k<n) {
                int power=0;
                size_t i;
                for(i=k;i<n;i++) {
                    power=power*10+(p->src[start+i]-'0');
                    if(power>HHD_MAX_POWER) return hhd_fail_(p,HHD_ERR_RANGE,start);
                }
                s=hhd_named_(p->ctx,p->registry,p->src+start,k,&u);
                if(s==HHD_OK) s=hhd_unit_pow(&u,power,&u);
            }
        }
        if(s!=HHD_OK) return hhd_fail_(p,s,start);
    } else return hhd_fail_(p,HHD_ERR_SYNTAX,start);
    save=p->pos; hhd_space_(p);
    if(hhd_peek_(p)=='^') {
        int power=0,sign=1;
        p->pos++; hhd_space_(p);
        if(hhd_peek_(p)=='+' || hhd_peek_(p)=='-') {
            if(hhd_peek_(p)=='-') sign=-1;
            p->pos++;
        }
        if(!hhd_digit_(hhd_peek_(p))) return hhd_fail_(p,HHD_ERR_SYNTAX,p->pos);
        do {
            power=power*10+(hhd_peek_(p)-'0'); p->pos++;
            if(power>HHD_MAX_POWER) return hhd_fail_(p,HHD_ERR_RANGE,p->pos);
        } while(hhd_digit_(hhd_peek_(p)));
        s=hhd_unit_pow(&u,power*sign,&u);
        if(s!=HHD_OK) return hhd_fail_(p,s,start);
    } else p->pos=save;
    *out=u; return HHD_OK;
}

static hhd_status hhd_expr_(hhd_parser_ *p,unsigned depth,hhd_unit_t *out)
{
    hhd_unit_t left,right;
    hhd_status s=hhd_atom_(p,depth,&left);
    if(s!=HHD_OK) return s;
    for(;;) {
        size_t save=p->pos;
        char c;
        int op=1;
        hhd_space_(p); c=hhd_peek_(p);
        if(c=='*' || c=='/') { if(c=='/') op=-1; p->pos++; }
        else if(p->pos<p->len &&
                (hhd_alpha_(c) || hhd_digit_(c) || c=='.' || c=='(') &&
                (p->pos>save || (save && hhd_digit_(p->src[save-1]) && hhd_alpha_(c)))) {
            /* Implicit multiplication with whitespace or numeric-unit adjacency. */
        } else break;
        s=hhd_atom_(p,depth,&right); if(s!=HHD_OK) return s;
        s=hhd_unit_combine_(&left,&right,op,&left);
        if(s!=HHD_OK) return hhd_fail_(p,s,save);
    }
    *out=left; return HHD_OK;
}
static hhd_status hhd_parse_inner_(hhd_context_ *ctx,const hhd_registry_t *registry,
                                   const char *src,size_t len,hhd_unit_t *out,
                                   hhd_error_t *error)
{
    hhd_parser_ p={0};
    hhd_unit_t u;
    hhd_status s;
    p.ctx=ctx; p.registry=registry; p.src=src; p.len=len; p.status=HHD_OK;
    s=hhd_expr_(&p,0,&u);
    if(s==HHD_OK) {
        hhd_space_(&p);
        if(p.pos!=len) s=hhd_fail_(&p,HHD_ERR_SYNTAX,p.pos);
    }
    if(s==HHD_OK) *out=u;
    if(error) { error->status=s; error->offset=s==HHD_OK?len:p.where; error->input=HHD_INPUT_EXPRESSION; }
    return s;
}
hhd_status hhd_parse_n(const hhd_registry_t *registry,const char *source,
                       size_t length,hhd_unit_t *out,hhd_error_t *error)
{
    hhd_context_ ctx={0};
    hhd_status s=HHD_OK;
    if(!source || !out || (registry && registry->count && !registry->definitions))
        s=HHD_ERR_ARGUMENT;
    else if(length>HHD_MAX_EXPRESSION_BYTES) s=HHD_ERR_LIMIT;
    if(s!=HHD_OK) {
        if(error) { error->status=s; error->offset=0; error->input=HHD_INPUT_EXPRESSION; }
        return s;
    }
    return hhd_parse_inner_(&ctx,registry,source,length,out,error);
}
hhd_status hhd_parse(const hhd_registry_t *registry,const char *source,
                     hhd_unit_t *out,hhd_error_t *error)
{
    return hhd_parse_n(registry,source,source?hhd_text_len_(source):0,out,error);
}
hhd_status hhd_prepare_conversion(hhd_conversion_t *out,const hhd_unit_t *from,
                                  const hhd_unit_t *to)
{
    hhd_conversion_t r={0};
    hhd_status s;
    hhd_factor_t diff;
    if(!out) return HHD_ERR_ARGUMENT;
    out->ready=0;
    if(!hhd_unit_good_(from) || !hhd_unit_good_(to)) return HHD_ERR_ARGUMENT;
    if(!hhd_dim_equal(&from->dim,&to->dim)) return HHD_ERR_DIMENSION;
    if(from->kind!=to->kind) return HHD_ERR_AFFINE;
    r.dim=from->dim; r.kind=from->kind;
    s=hhd_factor_div_(from->scale,to->scale,&r.scale); if(s!=HHD_OK) return s;
    s=hhd_factor_add_(from->offset,hhd_neg_(to->offset),&diff); if(s!=HHD_OK) return s;
    s=hhd_factor_div_(diff,to->scale,&r.offset); if(s!=HHD_OK) return s;
    r.ready=1; *out=r; return HHD_OK;
}
/* Standalone human reference names may be resolved using the known dimension
 * of the opposite side. Do not reinterpret an ambiguous compound expression
 * or an actual duplicate/shadowed registry name. */
static hhd_status hhd_reference_(const hhd_registry_t *registry,const char *name,
                                  const hhd_unit_t *expected,hhd_unit_t *out)
{
    static const char *const fields[]={"footballfield_length","footballfield_area"};
    static const char *const pools[]={"olympicpool_length","olympicpool_area","olympicpool_volume"};
    const char *const *candidates=NULL;
    size_t n,count=0,i,matches=0;
    hhd_lookup_ existing;
    hhd_unit_t matched;
    if(!name) return HHD_ERR_ARGUMENT;
    while(*name==' ' || *name=='\t' || *name=='\n' || *name=='\r') name++;
    n=strlen(name);
    while(n && (name[n-1]==' ' || name[n-1]=='\t' || name[n-1]=='\n' || name[n-1]=='\r')) n--;
    if(hhd_find_(registry,name,n,&existing)!=HHD_ERR_UNKNOWN) return HHD_ERR_AMBIGUOUS;
    if(hhd_name_eq_("footballfield",name,n) || hhd_name_eq_("americanfootballfield",name,n)) {
        candidates=fields; count=2;
    } else if(hhd_name_eq_("olympicpool",name,n) || hhd_name_eq_("olympicswimmingpool",name,n)) {
        candidates=pools; count=3;
    } else return HHD_ERR_AMBIGUOUS;
    for(i=0;i<count;i++) {
        hhd_unit_t u;
        if(hhd_parse(NULL,candidates[i],&u,NULL)==HHD_OK &&
           hhd_dim_equal(&u.dim,&expected->dim) && u.kind==expected->kind) {
            matched=u; matches++;
        }
    }
    if(matches!=1) return HHD_ERR_AMBIGUOUS;
    *out=matched; return HHD_OK;
}

hhd_status hhd_make_conversion_ex(hhd_conversion_t *out,const hhd_registry_t *registry,
                                  const char *from,const char *to,hhd_error_t *error)
{
    hhd_unit_t a,b;
    hhd_error_t ea,eb;
    hhd_status sa,sb,s;
    if(!out) {
        if(error) {error->status=HHD_ERR_ARGUMENT; error->offset=0; error->input=HHD_INPUT_PAIR;}
        return HHD_ERR_ARGUMENT;
    }
    out->ready=0;
    sa=hhd_parse(registry,from,&a,&ea);
    if(sa!=HHD_OK && sa!=HHD_ERR_AMBIGUOUS) {
        if(error) {*error=ea;error->input=HHD_INPUT_FROM;} return sa;
    }
    sb=hhd_parse(registry,to,&b,&eb);
    if(sa==HHD_ERR_AMBIGUOUS && sb==HHD_OK)
        sa=hhd_reference_(registry,from,&b,&a);
    else if(sa==HHD_OK && sb==HHD_ERR_AMBIGUOUS)
        sb=hhd_reference_(registry,to,&a,&b);
    if(sa!=HHD_OK) { if(error) {*error=ea;error->input=HHD_INPUT_FROM;} return sa; }
    if(sb!=HHD_OK) { if(error) {*error=eb;error->input=HHD_INPUT_TO;} return sb; }
    s=hhd_prepare_conversion(out,&a,&b);
    if(error) { error->status=s;error->offset=0;error->input=HHD_INPUT_PAIR; }
    return s;
}
hhd_status hhd_make_conversion(hhd_conversion_t *out,const char *from,const char *to)
{ return hhd_make_conversion_ex(out,NULL,from,to,NULL); }
int hhd_conversion_is_exact(const hhd_conversion_t *p)
{ return p && p->ready && p->scale.den && p->offset.den; }
hhd_status hhd_convert(const hhd_conversion_t *p,double x,double *out)
{
    double y;
    if(!p || !p->ready || !out) return HHD_ERR_ARGUMENT;
    y=x*p->scale.value;
    *out=p->offset.sign?y+p->offset.value:y;
    return HHD_OK;
}
hhd_status hhd_convert_f64(const hhd_conversion_t *p,const double *input,
                           double *output,size_t count)
{
    size_t i;
    double a,b;
    if(!p || !p->ready || (count && (!input || !output)) ||
       count>SIZE_MAX/sizeof(double)) return HHD_ERR_ARGUMENT;
    a=p->scale.value; b=p->offset.value;
    if(p->offset.sign) for(i=0;i<count;i++) output[i]=input[i]*a+b;
    else for(i=0;i<count;i++) output[i]=input[i]*a;
    return HHD_OK;
}
const char *hhd_status_string(hhd_status s)
{
    switch(s) {
    case HHD_OK:return "ok";
    case HHD_ERR_ARGUMENT:return "invalid argument";
    case HHD_ERR_SYNTAX:return "syntax error";
    case HHD_ERR_UNKNOWN:return "unknown unit";
    case HHD_ERR_AMBIGUOUS:return "ambiguous unit name";
    case HHD_ERR_DIMENSION:return "incompatible dimensions";
    case HHD_ERR_AFFINE:return "point/interval mismatch or point algebra";
    case HHD_ERR_RANGE:return "numeric or dimensional range error";
    case HHD_ERR_CYCLE:return "cyclic unit definition";
    case HHD_ERR_LIMIT:return "expression or resolution limit";
    default:return "unknown status";
    }
}
#ifdef __cplusplus
}
#endif
#endif /* HOGSHEAD_IMPLEMENTATION */
