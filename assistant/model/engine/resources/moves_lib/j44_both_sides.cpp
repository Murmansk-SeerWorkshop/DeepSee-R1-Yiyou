 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult effect_547_both_sides_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 547, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 547, args,
                     "布局=[owner,target,anomaly,rounds]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 547, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 547, args, "异常码越界");
    EFFECT_ARG_GUARD(rounds > 0, 547, args, "需要 rounds>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    (void)g_core->apply_anomaly_checked(ctx, self, anomaly, rounds, self, 100,
                                        ChanceSource::Skill);
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, rounds, self, 100,
                                        ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(547, effect_547_both_sides_anomaly)
