 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "foe_bound.h"
#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
int j225_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j225_1058_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->apply_anomaly_checked
        || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int pct = a.int_args[2];
    const int anomaly = a.int_args[3];
    const int rounds = a.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    if (j225_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    if (c->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        c, opp, anomaly, random_anomaly_duration(), self, pct, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
     
     
    if (rounds > 0) {
        foe_bound::seal(c, self, 1058, SealKind::SEAL_ATTACK, rounds,  false,
                        c->roundCount + int(c->is_second_mover(self)));
    }
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1058_hit_anomaly_else_seal_attack(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1058, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1058, args,
                     "1058 布局=[owner,target,pct,anomaly,rounds]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1058,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1058, args, "异常码越界（≤43）");
     
    const std::vector<int> payload{self, opp, args.int_args[2], anomaly, args.int_args[4]};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1058, 0, self, -1, EffectArgs(payload), &j225_1058_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1058;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1058, effect_1058_hit_anomaly_else_seal_attack)
