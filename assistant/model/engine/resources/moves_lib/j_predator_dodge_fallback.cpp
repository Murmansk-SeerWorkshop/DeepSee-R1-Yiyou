 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k1489PredatorAuditBase = 996489100;    
constexpr int k1489LandedAuditBase = 996489200;      

 

 
EffectResult j260_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (opp < 0 || opp > 1 || pct < 0) {
        return EffectResult::kOk;
    }
     
    ctx->ws.hit_rate_mod[opp] *= (1.0f - static_cast<float>(pct) / 100.0f);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1489_predator_anomaly_or_dodge(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1489, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1489, args,
                     "1489 布局=[owner,target,概率,异常,回合,闪避%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    const int dodge = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1489, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1489, args,
                     "{1} 须为合法异常码");
    EFFECT_ARG_GUARD(chance >= 0 && rounds >= 0 && dodge >= 0, 1489, args,
                     "需要 概率/回合/闪避% >= 0（在位即消费）");

    const bool predator = is_predator(ctx, owner);
    ctx->plugin_storage[k1489PredatorAuditBase + owner] = predator ? 1 : 0;
    const bool landed = predator && g_core && g_core->apply_anomaly_checked &&
        anomaly_triggered(g_core->apply_anomaly_checked(
            ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill));
    ctx->plugin_storage[k1489LandedAuditBase + owner] = landed ? 1 : 0;
    if (landed) {
        return EffectResult::kOk;
    }

     
    if (rounds > 0) {
        ctx->ws.hit_rate_mod[target] *= (1.0f - static_cast<float>(dodge) / 100.0f);
        register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1489, rounds,
                              {owner, target, dodge}, &j260_dodge_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1489, effect_1489_predator_anomaly_or_dodge)
