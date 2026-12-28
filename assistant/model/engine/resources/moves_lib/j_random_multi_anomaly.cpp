 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

constexpr int k549AuditBase = 990549100;    

 
const std::vector<int>& pool_549() {
    static const std::vector<int> kPool = {2, 5, 1, 6, 7, 0};
    return kPool;
}

 
 
EffectResult effect_549_random_multi_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 549, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 549, args,
                     "549 布局=[owner,target,种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     549, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count >= 0, 549, args, "需要 种数 ≥ 0（0 在位即消费：自然 no-op）");
    if (!g_core || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, target, pool_549(), count,  100, owner, ChanceSource::Skill);
    ctx->plugin_storage[k549AuditBase + owner] = r.requested * 1000 + r.landed;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(549, effect_549_random_multi_anomaly)
