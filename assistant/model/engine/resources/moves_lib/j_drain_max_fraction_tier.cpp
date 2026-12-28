 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1263_drain_max_fraction_tier(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1263, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1263, args,
                     "1263 布局=[owner,target,常规分母,低体分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom_normal = args.int_args[2];
    const int denom_low = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1263, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom_normal > 0 && denom_low > 0, 1263, args,
                     "需要 两个分母 > 0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
     
    const int self_hp = ctx->getPet(owner).hp;
    const int opp_hp = ctx->getPet(opp).hp;
    const int denom = (self_hp < opp_hp) ? denom_low : denom_normal;
    (void)g_core->drain_hp(ctx,  owner,  opp, denom);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1263, effect_1263_drain_max_fraction_tier)
