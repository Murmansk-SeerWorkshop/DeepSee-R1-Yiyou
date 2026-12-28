 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
int j92_bucket_acting_side(const BattleContext* ctx) {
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

 
 
EffectResult j92_percent_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->deal_pink_damage || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int denom = a.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (c->roundCount <= a.int_args[4]) {
        return EffectResult::kOk;    
    }
    if (j92_bucket_acting_side(c) != self || !used_skill_this_round(c, self)) {
        return EffectResult::kOk;    
    }
    const int amount = c->getPet(opp).hp > 0 ? max_hp_of(c, opp) / denom : 0;
    if (amount > 0) {
        (void)g_core->deal_pink_damage(c, opp, amount, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1213_percent_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1213, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1213, args,
                     "1213 布局=[owner,target,rounds,denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1213, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 1213, args, "需要 回合/分母 > 0");
    std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    payload.push_back(ctx->roundCount);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(ctx, st, owner, 1213, rounds, payload,
                                    &j92_percent_tick);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1213, effect_1213_percent_window)
