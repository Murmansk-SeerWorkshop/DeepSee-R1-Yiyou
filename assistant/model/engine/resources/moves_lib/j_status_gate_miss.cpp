 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k686AuditBase = 996860100;    

 
 
EffectResult j257_686_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[target] = 0.0f;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_686_status_gate_miss(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 686, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 686, args,
                     "686 布局=[owner,target,异常码,回合数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     686, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 686, args, "需要 回合数 > 0");

    const bool gate = is_valid_abnormal_status_id(anomaly) && g_core
                      && g_core->has_active_anomaly
                      && g_core->has_active_anomaly(ctx, target, anomaly);
    ctx->plugin_storage[k686AuditBase + owner] = gate ? 1 : 0;
    if (!gate) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 686, rounds,
                                {owner, target}, &j257_686_miss_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(686, effect_686_status_gate_miss);
