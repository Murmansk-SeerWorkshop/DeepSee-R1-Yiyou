 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_774_hp_lead_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= ctx->getPet(target).hp) {
        return EffectResult::kOk;    
    }
    const int amount = max_hp_of(ctx, target) / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1086_hp_behind_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp >= ctx->getPet(target).hp) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(774, effect_774_hp_lead_percent);
SKILL_EFFECT(1086, effect_1086_hp_behind_amp);
