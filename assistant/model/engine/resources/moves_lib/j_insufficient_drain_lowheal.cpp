 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

}   

 
 
EffectResult effect_947_insufficient_damage_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 947, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 947, args,
                     "947 布局=[owner,target,阈值,分母]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 947, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && denom > 0, 947, args, "需要 阈值/分母 > 0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int final_damage = ctx->resolvedDamage.final;
    if (final_damage >= threshold) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(ctx, self, target, denom);
    return EffectResult::kOk;
}

 
 
EffectResult effect_997_lowhp_heal_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 997, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 997, args,
                     "997 布局=[owner,target,门分母,恢复分母]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom_gate = args.int_args[2];
    const int denom_heal = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 997, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom_gate > 0 && denom_heal > 0, 997, args, "需要 分母 > 0");
    if (!g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    if (ctx->getPet(self).hp >= max_hp / denom_gate) {
        return EffectResult::kOk;    
    }
    const int heal = max_hp / denom_heal;
    if (heal <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, self, heal);
    (void)g_core->deal_pink_damage(ctx, target, heal, DamageKind::PERCENT_VALUE, self);
    return EffectResult::kOk;
}

SKILL_EFFECT(947, effect_947_insufficient_damage_drain)
SKILL_EFFECT(997, effect_997_lowhp_heal_reflect)
