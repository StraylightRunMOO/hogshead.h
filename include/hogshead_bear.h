/* Optional BEAR integration: rank spelling suggestions only.
 * No silent correction, no case folding, and no fuzzy unit symbols.
 * Define BEAR_IMPLEMENTATION in a C11 TU per BEAR's documentation.
 */
#ifndef HOGSHEAD_BEAR_H_INCLUDED
#define HOGSHEAD_BEAR_H_INCLUDED
#include <string.h>
#include "hogshead.h"
#ifndef BEAR_H
#include "bear.h"
#endif

typedef struct hhd_suggestion_t {
    const char *name;
    size_t distance;
} hhd_suggestion_t;

/* Rank registry names (min four bytes of ASCII alphabetical name; underscore
 * permitted) using byte Levenshtein distance. If dim is supplied, candidates
 * must resolve to compatible dimensions. Return number of entries written.
 * Suggestions are sorted by edit distance then lexicographically. out must
 * hold capacity entries, and names remain borrowed from registry or static
 * builtins. Invalid input returns zero. No replacement is performed.
 * This is deliberately a single-token diagnostic, not a general fuzzy parser.
 */
static inline size_t hhd_suggest_names(const hhd_registry_t *registry,
                                      const char *token,const hhd_dim_t *dim,
                                      size_t max_distance,hhd_suggestion_t *out,
                                      size_t capacity)
{
    size_t n,i,j,count=0,total=hhd_builtin_count();
    if(!token || (!out && capacity) || !capacity ||
       (registry && registry->count && !registry->definitions) ||
       (registry && registry->count>SIZE_MAX-total)) return 0;
    n=strlen(token);
    if(n<4 || n>127) return 0;
    for(i=0;i<n;i++) {
        unsigned char c=(unsigned char)token[i];
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_')) return 0;
    }
    if(registry) total+=registry->count;
    for(i=0;i<total;i++) {
        const char *name=i<hhd_builtin_count()?hhd_builtin_name(i):
            registry->definitions[i-hhd_builtin_count()].name;
        size_t len,d,pos;
        hhd_unit_t unit;
        int valid=1;
        if(!name) continue;
        len=strlen(name);
        if(len<4 || len>127 || (len>n?len-n:n-len)>max_distance) continue;
        for(j=0;j<len;j++) {
            unsigned char c=(unsigned char)name[j];
            if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_')) {valid=0;break;}
        }
        if(!valid) continue;
        d=bear_levenshtein_distance(token,n,name,len);
        if(d>max_distance) continue;
        if(hhd_parse(registry,name,&unit,NULL)!=HHD_OK ||
           (dim && !hhd_dim_equal(dim,&unit.dim))) continue;
        pos=0;
        while(pos<count && (out[pos].distance<d ||
              (out[pos].distance==d && strcmp(out[pos].name,name)<0))) pos++;
        if(pos<count && out[pos].distance==d && !strcmp(out[pos].name,name)) continue;
        if(pos>=capacity) continue;
        if(count<capacity) count++;
        for(j=count-1;j>pos;j--) out[j]=out[j-1];
        out[pos].name=name; out[pos].distance=d;
    }
    return count;
}
#endif
