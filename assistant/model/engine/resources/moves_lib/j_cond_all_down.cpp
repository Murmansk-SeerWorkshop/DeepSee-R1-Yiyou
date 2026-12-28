 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>

namespace {

 
inline int j21_count_boost_kinds(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
EffectResult effect_857_conditional_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 857, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 857, args,
                     "857 布局=[owner,target,概率,级数,先手概率,先手级数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     857, args, "需要 owner/target ∈ {0,1}");
    const bool first = acting_side_is_first(ctx);
    const int chance = first ? args.int_args[4] : args.int_args[2];
    const int amount = first ? args.int_args[5] : args.int_args[3];
    EFFECT_ARG_GUARD(chance > 0 && amount > 0, 857, args, "需要 概率/级数 > 0");
    if (!roll_skill_percent(*ctx, 857, 0, owner, target, chance)) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, amount, owner);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_577_boost_gate_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 577, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 577, args,
                     "577 布局=[owner,target,槽位码,负增量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slot = args.int_args[2];
    const int magnitude = -args.int_args[3];    
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     577, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 577, args,
                     "需要 槽位码 ∈ [0,5]");
    EFFECT_ARG_GUARD(magnitude > 0, 577, args, "需要 增量 ≠ 0（载体恒负）");
    if (j21_count_boost_kinds(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->stat_drop) {
        (void)g_core->stat_drop(ctx, target, slot, magnitude, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(857, effect_857_conditional_all_down)
SKILL_EFFECT(577, effect_577_boost_gate_drop)
