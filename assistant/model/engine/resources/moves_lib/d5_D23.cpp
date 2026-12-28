 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {
EffectResult effect_1002_conditional_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) return EffectResult::kOk;
    const int owner = args.int_args[0];
    if (owner >= 0 && owner <= 1 && ctx->has_any_active_abnormal_status(1 - owner)) {
        ctx->ws.preemptive_level[owner] += args.int_args[2];
    }
    return EffectResult::kOk;
}
}   

SKILL_EFFECT(1002, effect_1002_conditional_priority);
