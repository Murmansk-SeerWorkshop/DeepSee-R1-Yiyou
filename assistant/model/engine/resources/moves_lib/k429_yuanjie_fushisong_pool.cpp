 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2132BranchAudit  = 1021320001;    
constexpr int k2132AttachAudit  = 1021320002;    
constexpr int k2132FearAudit    = 1021320003;    

 
constexpr int kShiTiBase = 4695010;    
                                       

 
 
bool k429_shiti_held(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const auto it = ctx->plugin_storage.find(kShiTiBase + side);
    if (it == ctx->plugin_storage.end()) {
        return false;
    }
    const int expiry = any_int_or(it->second, 0);
    return expiry > 0 && expiry >= ctx->roundCount;
}

}   

 
 
EffectResult effect_2132_shiti_cond_amp_or_attach(BattleContext* ctx,
                                                  const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2132, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2132, args,
                     "2132 布局=[owner,target]（零参载体，引擎注入双方）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     2132, args, "需要 owner/target ∈ {0,1} 且不同侧");
    if (k429_shiti_held(ctx, target)) {
         
         
        ctx->ws.damage_add_pct[owner] += 100.0f;
        ctx->plugin_storage[k2132BranchAudit + owner] = 1;
        return EffectResult::kOk;
    }
     
     
    const int expiry = ctx->roundCount + 3 - 1;
    ctx->plugin_storage[kShiTiBase + target] = expiry;
    ctx->plugin_storage[k2132AttachAudit + owner] = expiry;
    int fear_landed = 0;
    if (g_core && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, target, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), owner, 100, ChanceSource::Skill);
        fear_landed =
            (r == ApplyAnomalyResult::SUCCESS
             || r == ApplyAnomalyResult::REPLACED_EXISTING
             || r == ApplyAnomalyResult::DURATION_EXTENDED) ? 1 : 0;
    }
    ctx->plugin_storage[k2132FearAudit + owner] = fear_landed;
    ctx->plugin_storage[k2132BranchAudit + owner] = 2;
    return EffectResult::kOk;
}

 
SKILL_EFFECT(2132, effect_2132_shiti_cond_amp_or_attach)
