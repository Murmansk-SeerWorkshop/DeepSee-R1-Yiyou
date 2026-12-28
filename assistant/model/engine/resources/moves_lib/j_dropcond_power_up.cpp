 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool foe_has_drop(const BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

EffectResult effect_1953_dropcond_power_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (!foe_has_drop(ctx, opp)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    view = view * (100 + pct) / 100;
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1953, effect_1953_dropcond_power_up);
