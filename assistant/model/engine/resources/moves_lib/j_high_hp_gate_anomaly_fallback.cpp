 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1570ResultBase = 991570000;     
constexpr int k1570FallbackBase = 991570001;   

 
 
EffectResult effect_1570_high_hp_gate_anomaly_fallback(BattleContext* ctx,
                                                       const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1570, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1570, args,
                     "1570 布局=[owner,target,概率,异常,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1570, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100 && denom > 0, 1570, args,
                     "需要 概率∈(0,100] 且 分母>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1570, args, "需要合法异常 id");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const bool higher = ctx->getPet(self).hp > ctx->getPet(opp).hp;
    const ApplyAnomalyResult r = higher ? g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, pct, ChanceSource::Skill) : ApplyAnomalyResult::ROLL_FAILED;
    ctx->plugin_storage[k1570ResultBase + self * 2] = static_cast<int>(r);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    const int amount = max_hp_of(ctx, opp) / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1570FallbackBase + self * 2] = amount;
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1570, effect_1570_high_hp_gate_anomaly_fallback)
