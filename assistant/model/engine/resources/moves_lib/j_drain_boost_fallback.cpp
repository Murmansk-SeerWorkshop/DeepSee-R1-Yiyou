 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
inline bool j213_has_no_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

 
 
EffectResult effect_1928_drain_boost_or_drain_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1928, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1928, args,
                     "1928 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1928, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1928, args, "需要 分母 > 0");
    if (!g_core || !g_core->transfer_stat_boosts || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    if (j213_has_no_stat_boost(ctx, opp)) {
        (void)g_core->drain_hp(ctx, owner, opp, denom);
    } else {
        (void)g_core->transfer_stat_boosts(ctx, opp, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1928, effect_1928_drain_boost_or_drain_hp)
