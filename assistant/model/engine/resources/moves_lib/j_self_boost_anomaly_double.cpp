 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kAuditBase = 991562000;    

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
 
EffectResult effect_562_self_boost_anomaly_double(BattleContext* ctx,
                                                  const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 562, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 562, args,
                     "562 布局=[owner,target,六槽×6,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[8];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     562, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 562, args,
                     "异常码越界（≤43）");

    int mult = 1;
    if (g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, anomaly)) {
        mult = 2;
    }
    ctx->plugin_storage[kAuditBase + self] = mult;
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta != 0) {
            (void)g_core->stat_change(ctx, self, kStatMap[i], delta * mult);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(562, effect_562_self_boost_anomaly_double)
