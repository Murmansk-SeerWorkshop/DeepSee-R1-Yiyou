 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
bool j124_has_any_positive_boost(const BattleContext* ctx, int side) {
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

}   

 
 
EffectResult effect_890_boost_damage_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 890, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 890, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     890, args, "owner/target 越界");
    if (j124_has_any_positive_boost(ctx, self)) {
        amp_extra(ctx, self, 100);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_488_lowhp_cond_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 488, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 488, args,
                     "488 布局=[owner,target,hp阈值,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int hp_threshold = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 488, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(hp_threshold > 0 && pct > 0, 488, args, "需要 hp阈值/pct > 0");
    if (ctx->getPet(target).hp < hp_threshold) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_987_append_fixed_anomaly_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 987, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 987, args,
                     "987 布局=[owner,target,固伤,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 987, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 987, args, "需要 固伤 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 987, args, "异常码越界（≤43）");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int amount = fixed;
    if (g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, anomaly)) {
        amount *= 2;    
    }
    (void)g_core->fixed_damage(ctx, opp, amount);
    return EffectResult::kOk;
}

SKILL_EFFECT(890, effect_890_boost_damage_double)
SKILL_EFFECT(488, effect_488_lowhp_cond_amp)
SKILL_EFFECT(987, effect_987_append_fixed_anomaly_double)
