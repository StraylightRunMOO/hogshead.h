/* Optional integration: emit hogshead conversion plans into reckon.h SSA.
 * Both dependencies use their ordinary implementation macros in one C TU.
 * This adapter is header-only and retains neither input pointers nor context.
 */
#ifndef HOGSHEAD_RECKON_H_INCLUDED
#define HOGSHEAD_RECKON_H_INCLUDED
#include "hogshead.h"
#include "reckon.h"

/* Build a finalized rk_program with one parameter. Provide >=5 instruction
 * slots for affine conversions, >=3 for scale-only. Outputs follow reckon
 * initialization semantics. No unit parsing or plan allocation here.
 * The scalar backend uses the same rounded factors and operation grouping;
 * compile with implicit FP contraction disabled for parity. */
static inline rk_status hhd_to_reckon(const hhd_conversion_t *plan,
                                      rk_program *program,rk_instruction *code,
                                      size_t capacity)
{
    rk_ref x,a,result,args[2];
    rk_status s;
    if(!plan || !plan->ready) return RK_ERR_ARGUMENT;
    s=rk_program_init(program,code,capacity,1,0);
    if(s!=RK_OK) return s;
    s=rk_emit_parameter(program,0,&x); if(s!=RK_OK) return s;
    s=rk_emit_constant(program,plan->scale.value,&a); if(s!=RK_OK) return s;
    args[0]=x; args[1]=a;
    s=rk_emit(program,RK_MUL,args,2,&result); if(s!=RK_OK) return s;
    if(plan->offset.sign) {
        s=rk_emit_constant(program,plan->offset.value,&a); if(s!=RK_OK) return s;
        args[0]=result; args[1]=a;
        s=rk_emit(program,RK_ADD,args,2,&result); if(s!=RK_OK) return s;
    }
    return rk_program_finish(program,result);
}
#endif
