 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

 
 
EffectResult effect_552_statused_chance_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 552, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 552, args,
                     "552 布局=[owner,target,概率,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     552, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && amount > 0, 552, args, "需要 概率/固伤 > 0");
    if (!ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 552, 1, owner, target, chance) && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_194_conditional_lifesteal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int cond_status = args.int_args[3];
    const int denom2 = args.int_args[4];
    if (owner < 0 || owner > 1 || denom <= 0 || denom2 <= 0
        || !is_valid_abnormal_status_id(cond_status)) {
        return EffectResult::kOk;
    }
    const int raw = ctx->ws.raw_attack_damage[owner];    
    if (raw <= 0) {
        return EffectResult::kOk;
    }
    const bool cond = g_core->has_active_anomaly
                          ? g_core->has_active_anomaly(ctx, target, cond_status)
                          : false;
    const int healed = cond ? raw / denom2 : raw / denom;
    if (healed > 0) {
        (void)g_core->heal_amount(ctx, owner, healed);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(552, effect_552_statused_chance_fixed)
SKILL_EFFECT(194, effect_194_conditional_lifesteal)
