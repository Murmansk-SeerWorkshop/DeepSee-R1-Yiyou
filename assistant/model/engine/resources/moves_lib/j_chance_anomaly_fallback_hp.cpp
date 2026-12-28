 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k974ResultBase = 990974100;     
constexpr int k974FallbackBase = 990974101;   

 
 
EffectResult effect_974_chance_anomaly_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 974, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 974, args,
                     "974 布局=[owner,target,概率,异常,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     974, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100 && denom > 0, 974, args,
                     "需要 概率∈(0,100] 且 分母>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 974, args, "需要合法异常 id");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, pct, ChanceSource::Skill);
    ctx->plugin_storage[k974ResultBase + self * 2] = static_cast<int>(r);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    const int amount = ctx->getPet(self).hp / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k974FallbackBase + self * 2] = amount;
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(974, effect_974_chance_anomaly_fallback)
