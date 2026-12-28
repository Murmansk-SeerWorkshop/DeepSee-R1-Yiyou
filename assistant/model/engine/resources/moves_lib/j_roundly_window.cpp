 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
int j70_bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
 
 
 
EffectResult j70_window_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !a.int_args || a.int_count < 8) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int chance = a.int_args[3];
    const int anomaly = a.int_args[4];
    const int fallback = a.int_args[5];
    const int kind = a.int_args[6];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (c->roundCount <= a.int_args[7]) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(c, self) || j70_bucket_acting_side(c) != self)
        return EffectResult::kOk;
    bool landed = false;
    if (chance > 0 && is_valid_abnormal_status_id(anomaly) && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
        landed = anomaly_triggered(r);
    }
    if (landed) {
        return EffectResult::kOk;
    }
     
    if (kind == 0) {
        if (!g_core->stat_drop || fallback <= 0) {
            return EffectResult::kOk;
        }
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(c, opp, i, fallback, self);
        }
    } else {
        if (!g_core->pp_reduce || fallback <= 0) {
            return EffectResult::kOk;
        }
        (void)g_core->pp_reduce(c, opp, fallback);
    }
    return EffectResult::kOk;
}

 
 
void j70_arm_window(BattleContext* ctx, int effect_id, int owner, const EffectArgs& args) {
    std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    payload.push_back(effect_id == 1181 ? 0 : 1);
    payload.push_back(ctx->roundCount);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(ctx, st, owner, effect_id,  args.int_args[2],
                                    payload, &j70_window_tick);
    }
}

}   

 
 
EffectResult effect_1181_roundly_window_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1181, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1181, args,
                     "1181 布局=[owner,target,rounds,chance,anomaly,fallback]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1181, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[5] > 0,
                     1181, args, "需要 rounds/chance/fallback > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1181, args,
                     "异常码越界（≤43）");
    j70_arm_window(ctx, 1181, owner, args);
    return EffectResult::kOk;
}

 
EffectResult effect_1766_roundly_window_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1766, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1766, args,
                     "1766 布局=[owner,target,rounds,chance,anomaly,fallback]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1766, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[5] > 0,
                     1766, args, "需要 rounds/chance/fallback > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1766, args,
                     "异常码越界（≤43）");
    j70_arm_window(ctx, 1766, owner, args);
    return EffectResult::kOk;
}

SKILL_EFFECT(1181, effect_1181_roundly_window_stats)
SKILL_EFFECT(1766, effect_1766_roundly_window_pp)
