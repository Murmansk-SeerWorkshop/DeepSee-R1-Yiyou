 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1940Audit        = 1019400001;    
constexpr int k1941Audit        = 1019410001;    
constexpr int k2133BranchAudit  = 1021330001;    
constexpr int k2133AttachAudit  = 1021330002;    
constexpr int k2133FatigueAudit = 1021330003;    

 
constexpr int kHuiNengBase = 4696000;    
constexpr int kShiNengBase = 4696010;    
constexpr int kHuiTiBase   = 4695000;    

 
bool j331_marker_held(const BattleContext* ctx, int base, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const auto it = ctx->plugin_storage.find(base + side);
    if (it == ctx->plugin_storage.end()) {
        return false;
    }
    const int expiry = any_int_or(it->second, 0);
    return expiry > 0 && expiry >= ctx->roundCount;
}

}   

 
 
EffectResult effect_1940_huineng_cond_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1940, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1940, args,
                     "1940 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1940, args, "需要 owner/target ∈ {0,1} 且互异");
    if (!j331_marker_held(ctx, kHuiNengBase, self)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 2;
    ctx->plugin_storage[k1940Audit + self] = 2;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1941_shineng_cond_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1941, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1941, args,
                     "1941 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1941, args, "需要 owner/target ∈ {0,1} 且互异");
    if (!j331_marker_held(ctx, kShiNengBase, opp)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 2;
    ctx->plugin_storage[k1941Audit + self] = 2;
    return EffectResult::kOk;
}

 
 
EffectResult effect_2133_huiti_cond_prio_or_attach(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2133, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2133, args,
                     "2133 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2133, args, "需要 owner/target ∈ {0,1} 且互异");
    if (j331_marker_held(ctx, kHuiTiBase, self)) {
         
        ctx->ws.preemptive_level[self] += 1;
        ctx->plugin_storage[k2133BranchAudit + self] = 1;
        return EffectResult::kOk;
    }
     
     
    const int expiry = ctx->roundCount + 3 - 1;
    ctx->plugin_storage[kHuiTiBase + self] = expiry;
    ctx->plugin_storage[k2133AttachAudit + self] = expiry;
    int fatigue_landed = 0;
    if (g_core && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fatigue),
            random_anomaly_duration(), self, 100, ChanceSource::Skill);
        fatigue_landed =
            (r == ApplyAnomalyResult::SUCCESS
             || r == ApplyAnomalyResult::REPLACED_EXISTING
             || r == ApplyAnomalyResult::DURATION_EXTENDED) ? 1 : 0;
    }
    ctx->plugin_storage[k2133FatigueAudit + self] = fatigue_landed;
    ctx->plugin_storage[k2133BranchAudit + self] = 2;
    return EffectResult::kOk;
}

 
SKILL_EFFECT(1940, effect_1940_huineng_cond_prio)
SKILL_EFFECT(1941, effect_1941_shineng_cond_prio)
SKILL_EFFECT(2133, effect_2133_huiti_cond_prio_or_attach)
