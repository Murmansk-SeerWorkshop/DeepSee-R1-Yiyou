 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1371_drain_if_not_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1371, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1371, args,
                     "1371 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1371, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1371, args, "需要 分母 > 0");
    if (ctx->getPet(owner).hp >= max_hp_of(ctx, owner)) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    (void)g_core->drain_hp(ctx,  owner,  opp, denom);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1371, effect_1371_drain_if_not_full)
