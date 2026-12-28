 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
inline bool j215_has_no_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

 
 
EffectResult effect_2004_no_boost_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2004, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2004, args,
                     "2004 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2004, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 2004, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2004, args, "需要 异常码 ∈ [0,43]");
    if (!j215_has_no_stat_boost(ctx, target)) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                        chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2004, effect_2004_no_boost_anomaly)
