 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
inline bool j35_has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1046_no_anomaly_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1046, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1046, args,
                     "1046 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1046, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1046, args, "需要 分母 > 0");
    if (ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->deal_pink_damage) {
        const int amount = max_hp_of(ctx, target) / denom;
        if (amount > 0 && ctx->getPet(target).hp > 0) {
            (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE,
                                           owner);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1198_no_drop_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1198, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1198, args,
                     "1198 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1198, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1198, args, "需要 pct > 0");
    if (j35_has_any_stat_drop(ctx, target)) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_943_def_sum_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 943, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 943, args,
                     "943 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     943, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 943, args, "需要 pct > 0");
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

}   

SKILL_EFFECT(1046, effect_1046_no_anomaly_pink)
SKILL_EFFECT(1198, effect_1198_no_drop_amp)
SKILL_EFFECT(943, effect_943_def_sum_pink)
