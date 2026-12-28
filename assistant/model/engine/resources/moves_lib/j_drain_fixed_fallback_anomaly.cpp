 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
 
EffectResult effect_1895_drain_fixed_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1895, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1895, args,
                     "1895 布局=[owner,target,amount,pct,anomaly]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int pct = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1895, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1895, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const bool immune = absorb_hp::take(ctx, owner, target, amount, DamageKind::FIXED).immune;
     
    if (immune && g_core->apply_anomaly_checked
        && roll_skill_percent(*ctx, 1895, 0, owner, target, pct)) {
        (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                            owner,  100, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1895, effect_1895_drain_fixed_then_anomaly)
