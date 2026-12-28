 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
int count_boost_kinds_3404(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
EffectResult effect_1158_boost_scaled_fixed(BattleContext* ctx, const EffectArgs& args) {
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
    const int kinds = count_boost_kinds_3404(ctx, owner);
    int amount = kinds / per * points;
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    if (is_predator(ctx, owner)) {
        amount *= 2;    
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1178_no_boost_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (count_boost_kinds_3404(ctx, owner) > 0) {
        return EffectResult::kOk;    
    }
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1158, effect_1158_boost_scaled_fixed);
SKILL_EFFECT(1178, effect_1178_no_boost_double);
