 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

 
 
EffectResult effect_141_frostbite_gate_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 141, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 141, args,
                     "141 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     141, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 141, args, "需要 固伤 > 0");
    if (!g_core || !g_core->has_active_anomaly || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, target,
                                    static_cast<int>(AbnormalStatusId::Frostbite))) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, target, amount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_657_cure_then_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 657, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 657, args,
                     "657 布局=[owner,target,状态码,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     657, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status) && amount > 0, 657, args,
                     "需要 合法状态码 + 固伤 > 0");
    if (!g_core || !g_core->cure_anomalies || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int cured =
        g_core->cure_anomalies(ctx, target, &status, 1);    
    if (cured <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, target, amount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_684_any_drop_fixed_self_clean(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 684, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 684, args,
                     "684 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     684, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 684, args, "需要 固伤 > 0");
    bool any_drop = false;
    for (const int side : {owner, target}) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            if (ctx->ability_levels[side][i] < 0) {
                any_drop = true;
            }
        }
    }
    if (!any_drop) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, amount);
    }
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            ctx->ability_levels[owner][i] = 0;
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(141, effect_141_frostbite_gate_fixed)
SKILL_EFFECT(657, effect_657_cure_then_fixed)
SKILL_EFFECT(684, effect_684_any_drop_fixed_self_clean)
