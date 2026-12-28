 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k159PctBase = 990159000;      
constexpr int k159ResultBase = 990159001;   

 
 
EffectResult effect_159_low_hp_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 159, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 159, args,
                     "159 布局=[owner,target,分母,概率,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int pct = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     159, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 159, args, "需要 分母 > 0");
     
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 159, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 159, args, "需要合法异常 id");

    ctx->plugin_storage[k159PctBase + self * 2] = pct;

     
    const int max_hp = max_hp_of(ctx, self);
    if (ctx->getPet(self).hp >= max_hp / denom) {
        ctx->plugin_storage[k159ResultBase + self * 2] = -1;    
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, pct, ChanceSource::Skill);
    ctx->plugin_storage[k159ResultBase + self * 2] = static_cast<int>(r);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(159, effect_159_low_hp_chance_anomaly)
