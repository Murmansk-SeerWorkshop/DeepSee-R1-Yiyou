 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
int j79_bucket_acting_side(const BattleContext* ctx) {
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

}   

 
EffectResult j79_474_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int slot = a.int_args[2];
    const int chance = a.int_args[3];
    const int up = a.int_args[4];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (j79_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    const int first = c->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (self != first) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*c, 474, 0, self, self, chance) || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(c, self, slot, up);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1057_boost_lost_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1057, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1057, args,
                     "1057 布局=[owner,target,rounds]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1057, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1057, args, "需要 rounds>0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
    limited_skill::during(ctx,self,1057,EventType::EVENT_STAT_BOOSTS_LOST,rounds,
        [self,opp](BattleContext* c, const BattleEvent& ev){
            if (ev.target==self) g_core->break_round_effects(c,opp);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_474_first_mover_self_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 474, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 474, args,
                     "474 布局=[owner,target,slot,chance,up]");
    const int self = args.int_args[0];
    const int slot = args.int_args[2];
    const int chance = args.int_args[3];
    const int up = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 474, args, "owner 越界");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 474, args,
                     "槽位越界");
    EFFECT_ARG_GUARD(chance > 0 && up > 0, 474, args, "需要 chance/up > 0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(474, 0, self, -1, EffectArgs(payload), &j79_474_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 474;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1057, effect_1057_boost_lost_break)
SKILL_EFFECT(474, effect_474_first_mover_self_up)
