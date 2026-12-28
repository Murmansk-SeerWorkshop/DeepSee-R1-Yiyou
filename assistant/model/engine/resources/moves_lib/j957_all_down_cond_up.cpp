 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult effect_957_all_down_cond_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 957, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 957, args,
                     "布局=[owner,target,drop,anomaly,extra]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int drop = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int extra = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 957, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(drop > 0 && extra > 0, 957, args, "需要 drop>0 && extra>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 957, args, "异常码越界");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, drop, self);
    }
    if (g_core->has_active_anomaly(ctx, opp, anomaly)) {
        all_stats_up(ctx, self, extra);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(957, effect_957_all_down_cond_up)
