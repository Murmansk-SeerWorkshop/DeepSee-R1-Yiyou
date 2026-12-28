 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_1133_level_match_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per = args.int_args[2];
    const int points = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || per <= 0 || points <= 0) {
        return EffectResult::kOk;
    }
    int matches = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] == ctx->ability_levels[target][i]) {
            ++matches;
        }
    }
    const int amount = matches / per * points;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1133, effect_1133_level_match_fixed);
