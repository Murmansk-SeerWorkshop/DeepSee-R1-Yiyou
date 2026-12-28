 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

 
int j43_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult effect_1017_shield_burst(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1017, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1017, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 1017, args,
                     "owner/target 越界");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int total = ctx->getPet(self).shield_bank_.total();
    if (total <= 0) {
        return EffectResult::kOk;    
    }
    int broken = 0;
    const int consumed = ctx->getPet(self).shield_bank_.consume(total, &broken);
    for (int i = 0; i < broken; ++i) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, -1, self});
    }
    if (consumed > 0) {
        (void)g_core->fixed_damage(ctx, opp, consumed);
    }
    return EffectResult::kOk;
}

 
EffectResult j43_767_punish_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->fixed_damage || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int amount = a.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (j43_bucket_acting_side(c) != self || !used_skill_this_round(c, self)) {
        return EffectResult::kOk;    
    }
    bool foe_has_drop = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (c->ability_levels[opp][i] < 0) {
            foe_has_drop = true;
        }
    }
    if (!foe_has_drop) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(c, opp, amount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_767_drop_punish_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 767, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 767, args,
                     "布局=[owner,target,rounds,amount]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 767, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 767, args, "需要 rounds>0 && amount>0");
     
    register_round_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION, self, 767, rounds,
                          {self, 1 - self, rounds, amount}, &j43_767_punish_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, self, 767, rounds,
                          {self, 1 - self, rounds, amount}, &j43_767_punish_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1017, effect_1017_shield_burst)
SKILL_EFFECT(767, effect_767_drop_punish_window)
