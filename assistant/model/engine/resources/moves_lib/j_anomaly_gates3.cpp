 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j128_has_any_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_434_boost_cond_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 434, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 434, args,
                     "434 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     434, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0, 434, args, "需要 概率 > 0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (!j128_has_any_boost(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(), owner,
                                        chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2158_dispel_cond_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2158, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2158, args,
                     "2158 布局=[owner,target,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2158, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->dispel_active_anomalies || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (g_core->dispel_active_anomalies(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(), owner,
                                         100, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(434, effect_434_boost_cond_anomaly)
SKILL_EFFECT(2158, effect_2158_dispel_cond_anomaly)
