 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAudit1956 = 991956100;    
constexpr int kAudit1292 = 991292100;    

 
 
bool j312_has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= 43; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_1956_no_anomaly_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1956, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1956, args,
                     "1956 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1956, args, "需要 owner/target ∈ {0,1} 且互异");
    if (j312_has_any_anomaly(ctx, opp)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 1;
    ctx->plugin_storage[kAudit1956 + self] = 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1292_low_hp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1292, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1292, args,
                     "1292 布局=[owner,target,先制量]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int bonus = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1292, args, "需要 owner/target ∈ {0,1} 且互异");
     
    if (ctx->getPet(self).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += bonus;
    ctx->plugin_storage[kAudit1292 + self] = bonus;
    return EffectResult::kOk;
}

SKILL_EFFECT(1956, effect_1956_no_anomaly_priority)
SKILL_EFFECT(1292, effect_1292_low_hp_priority)
