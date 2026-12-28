/* SPDX-License-Identifier: MIT. Optional exact ratio ABI interchange. */
#ifndef HOGSHEAD_NUMBERWANG_H
#define HOGSHEAD_NUMBERWANG_H
#include "hogshead.h"
#include "numberwang/number_abi.h"
static inline uint64_t hhd_nw_gcd_(uint64_t a,uint64_t b)
{
    while(b){uint64_t t=a%b;a=b;b=t;}return a;
}
/* Export exact reduced metadata only. No recovery from approximate double.
 * Output unchanged on error; zero canonicalized to positive zero. Inputs
 * and outputs are normally aligned, disjoint and caller-owned. Reentrant. */
static inline hhd_status hhd_factor_to_ratio(const hhd_factor_t *f,sl_ratio64 *out)
{
    sl_ratio64 r={0,1,0,{0}};
    if(!f||!out)return HHD_ERR_ARGUMENT;
    if(!f->den)return HHD_ERR_RANGE;
    if(!f->num) {
        if(f->den!=1||f->sign!=0)return HHD_ERR_ARGUMENT;
    } else {
        if((f->sign!=1&&f->sign!=-1)||hhd_nw_gcd_(f->num,f->den)!=1)
            return HHD_ERR_ARGUMENT;
        r.numerator=f->num;r.denominator=f->den;r.negative=(uint8_t)(f->sign<0);
    }
    *out=r;return HHD_OK;
}
/* Import canonical ABI v1 ratio; ignore reserved bytes per ABI. Negative
 * zero canonicalizes to Hogshead's unsigned zero. Cached double is an
 * approximation (not guaranteed correctly rounded). No allocation.
 * Same ownership, lifetime, aliasing, thread and error rules as export. */
static inline hhd_status hhd_factor_from_ratio(const sl_ratio64 *r,hhd_factor_t *out)
{
    hhd_factor_t f;
    if(!r||!out||!r->denominator||r->negative>1||
       hhd_nw_gcd_(r->numerator,r->denominator)!=1)return HHD_ERR_ARGUMENT;
    f.num=r->numerator;f.den=r->denominator;
    f.sign=f.num?(r->negative?-1:1):0;
    f.value=(double)f.num/(double)f.den;
    if(f.sign<0)f.value=-f.value;
    *out=f;return HHD_OK;
}
#endif

