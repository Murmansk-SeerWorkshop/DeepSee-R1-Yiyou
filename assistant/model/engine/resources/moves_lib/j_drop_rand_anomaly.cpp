 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991492200;    

bool has_any_stat_drop(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1492_drop_gate_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1492, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1492, args,
                     "1492 布局=[owner,target,种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1492, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count >= 0, 1492, args, "需要 种数 >= 0");
    if (!has_any_stat_drop(ctx, target)) {
        ctx->plugin_storage[kAuditBase + owner] = 0;
        return EffectResult::kOk;    
    }
    if (count == 0 || !g_core || !g_core->attach_random_anomalies) {
        ctx->plugin_storage[kAuditBase + owner] = 0;
        return EffectResult::kOk;
    }
    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, target, anomaly_pool_all(), count,  100, owner,
        ChanceSource::Skill);
    ctx->plugin_storage[kAuditBase + owner] = r.landed;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1492, effect_1492_drop_gate_random_anomaly)
