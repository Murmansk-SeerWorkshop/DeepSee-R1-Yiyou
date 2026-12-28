 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kRefreshAuditBase = 991586000;    
constexpr int kApplyAuditBase = 991586100;      

 
 
EffectResult effect_1586_apply_refresh(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1586, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1586, args,
                     "1586 布局=[owner,target,概率,施加码,检查码,刷新回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int apply_code = args.int_args[3];
    const int check_code = args.int_args[4];
    const int rounds = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1586, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1586, args, "概率须在 [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(apply_code)
                         && is_valid_abnormal_status_id(check_code),
                     1586, args, "异常码越界（≤43）");
    EFFECT_ARG_GUARD(rounds > 0, 1586, args, "刷新回合须 > 0");
     
    ctx->plugin_storage[kRefreshAuditBase + owner] = 0;
    ctx->plugin_storage[kApplyAuditBase + owner] = -1;
    if (!g_core) {
        return EffectResult::kOk;
    }

     
    if (g_core->has_active_anomaly && g_core->set_anomaly_rounds
        && g_core->has_active_anomaly(ctx, opp, check_code)) {
        const auto it = ctx->plugin_storage.find(kRefreshAuditBase + owner);
        ctx->plugin_storage[kRefreshAuditBase + owner] =
            (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
        (void)g_core->set_anomaly_rounds(ctx, opp, check_code, rounds);
        return EffectResult::kOk;
    }

     
    ctx->plugin_storage[kApplyAuditBase + owner] = -1;
    if (!g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult res =
        g_core->apply_anomaly_checked(ctx, opp, apply_code, random_anomaly_duration(), owner,
                                      chance, ChanceSource::Skill);
    ctx->plugin_storage[kApplyAuditBase + owner] = static_cast<int>(res);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1586, effect_1586_apply_refresh)
