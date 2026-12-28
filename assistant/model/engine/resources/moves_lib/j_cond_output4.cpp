 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_814_first_def_sum_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 814, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 814, args,
                     "814 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     814, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 814, args, "需要 pct > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int def_sum = ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::DEFENSE)
        + ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPECIAL_DEFENSE);
    const int amount = def_sum * pct / 100;
    if (amount > 0 && ctx->getPet(target).hp > 0) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_415_high_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 415, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 415, args,
                     "415 布局=[owner,target,阈值,回量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int heal = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     415, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && heal > 0, 415, args, "需要 阈值/回量 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, heal](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final <= threshold) {
                return;    
            }
            if (g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(c, owner, heal);
            }
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_476_second_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 476, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 476, args,
                     "476 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     476, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 476, args, "需要 点数 > 0");
     
    if (acting_side_is_first(ctx) || !executed_skill_this_round(ctx, 1-self)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, self, points);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(814, effect_814_first_def_sum_pink)
SKILL_EFFECT(415, effect_415_high_damage_heal)
SKILL_EFFECT(476, effect_476_second_heal)
