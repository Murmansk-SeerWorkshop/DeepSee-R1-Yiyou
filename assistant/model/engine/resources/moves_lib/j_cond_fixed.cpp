 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j144_has_any_boost(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
bool j144_has_any_drop(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_515_drop_cond_fixed_cure(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 515, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 515, args,
                     "515 布局=[owner,target,固伤]");
    const int self = args.int_args[0];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     515, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 515, args, "需要 固伤 > 0");
    if (!j144_has_any_drop(ctx, self)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, args.int_args[1], fixed);
    }
    if (g_core && g_core->clear_stat_drops) {
        (void)g_core->clear_stat_drops(ctx, self);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_685_boost_cond_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 685, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 685, args,
                     "685 布局=[owner,target,固伤]");
    const int self = args.int_args[0];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     685, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 685, args, "需要 固伤 > 0");
    if (!j144_has_any_boost(ctx, self)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, args.int_args[1], fixed);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(515, effect_515_drop_cond_fixed_cure)
SKILL_EFFECT(685, effect_685_boost_cond_fixed)
