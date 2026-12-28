 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k569MovedBase = 990569100;     
constexpr int k569DoubledBase = 990569101;   

 
 
EffectResult effect_569_devour_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 569, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 569, args,
                     "569 布局=[owner,target]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     569, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->transfer_stat_boosts || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    int moved_levels = 0;
    int before[BattleContext::kAbilityLevelSlotCount] = {};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            moved_levels += ctx->ability_levels[opp][i];
        }
        before[i] = ctx->ability_levels[self][i];
    }
    const int moved = g_core->transfer_stat_boosts(ctx, opp, self);
    int doubled = 0;
    if (moved > 0) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            const int delta = ctx->ability_levels[self][i] - before[i];
            if (delta > 0) {
                (void)g_core->stat_change(ctx, self, i, delta);    
                doubled += delta;
            }
        }
    }
    ctx->plugin_storage[k569MovedBase + self * 2] = moved_levels;
    ctx->plugin_storage[k569DoubledBase + self * 2] = doubled;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(569, effect_569_devour_boosts)
