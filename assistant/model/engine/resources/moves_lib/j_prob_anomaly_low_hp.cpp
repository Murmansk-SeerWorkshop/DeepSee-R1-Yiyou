 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1210PctBase = 990121000;      
constexpr int k1210ResultBase = 990121001;   

 
 
EffectResult effect_1210_chance_anomaly_low_hp_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1210, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1210, args,
                     "1210 布局=[owner,target,概率,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1210, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 1210, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1210, args, "需要合法异常 id");

    int declared = pct;
    if (ctx->getPet(self).hp < ctx->getPet(opp).hp) {
        declared = (declared > 50) ? 100 : declared * 2;    
    }
    ctx->plugin_storage[k1210PctBase + self * 2] = declared;
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, declared, ChanceSource::Skill);
    ctx->plugin_storage[k1210ResultBase + self * 2] = static_cast<int>(r);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1210, effect_1210_chance_anomaly_low_hp_double)
