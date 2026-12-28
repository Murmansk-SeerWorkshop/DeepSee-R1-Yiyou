 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_713_boost_sum_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 713, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 713, args,
                     "713 布局=[owner,target,每级固伤]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int per_level = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     713, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(per_level > 0, 713, args, "需要 每级固伤 > 0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int sum = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            sum += ctx->ability_levels[owner][i];    
        }
    }
    if (sum > 0) {
        (void)g_core->fixed_damage(ctx, opp, sum * per_level);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1772_drop_sum_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1772, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1772, args,
                     "1772 布局=[owner,target,每级固伤]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int per_level = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1772, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(per_level > 0, 1772, args, "需要 每级固伤 > 0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int sum = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            sum -= ctx->ability_levels[opp][i];    
        }
    }
    if (sum > 0) {
        (void)g_core->fixed_damage(ctx, opp, sum * per_level);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(713, effect_713_boost_sum_fixed)
SKILL_EFFECT(1772, effect_1772_drop_sum_fixed)
