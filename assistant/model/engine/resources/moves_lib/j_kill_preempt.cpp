 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kGateAuditBase = 991587100;      
constexpr int kBonusAuditBase = 991587200;     

 
int j301_bucket_acting_side(const BattleContext* ctx) {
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

void j301_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
EffectResult j301_preempt_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[1];
    if (self < 0 || self > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
     
    if (!used_skill_this_round(ctx, self) || !selected_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += bonus;
    j301_set_storage(ctx, kBonusAuditBase + self, bonus);
    return EffectResult::kOk;
}

 
EffectResult j301_kill_gate(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[1];
    if (self < 0 || self > 1 || j301_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(1 - self).hp > 0) {
        j301_set_storage(ctx, kGateAuditBase + self, 0);
        return EffectResult::kOk;    
    }
    j301_set_storage(ctx, kGateAuditBase + self, 1);
    if (bonus <= 0) {
        return EffectResult::kOk;    
    }
    (void)register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 1587,
                                       1, {self, bonus}, &j301_preempt_tick);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1587_kill_preempt(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1587, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1587, args,
                     "1587 布局=[owner,target,先制]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int bonus = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1587,
                     args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(bonus >= 0, 1587, args, "需要 先制 ≥ 0");
    const std::vector<int> payload{self, bonus};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1587, 0, self, -1, EffectArgs(payload), &j301_kill_gate);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1587;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1587, effect_1587_kill_preempt)
