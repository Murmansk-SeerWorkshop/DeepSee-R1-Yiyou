 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
int j130_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j130_691_kill_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->force_hp_to_zero || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int pct = a.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (j130_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    if (c->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*c, 691, 0, self, opp, pct)) {
        (void)g_core->force_hp_to_zero(c, opp, self);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_691_hit_chance_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 691, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 691, args,
                     "691 布局=[owner,target,概率]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 691, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0, 691, args, "需要 概率 > 0");
    const std::vector<int> payload{self, 1 - self, pct};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(691, 0, self, -1, EffectArgs(payload), &j130_691_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 691;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(691, effect_691_hit_chance_kill)
