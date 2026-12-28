 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j251_45_copy_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    c->ws.battle_attrs[self][NumericalPropertyIndex::DEFENSE] =
        c->ws.battle_attrs[1 - self][NumericalPropertyIndex::DEFENSE];
    return EffectResult::kOk;
}

 
 
EffectResult effect_45_copy_defense(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 45, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 45, args,
                     "45 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     45, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 45, args, "需要 回合 > 0");
     
    ctx->ws.battle_attrs[self][NumericalPropertyIndex::DEFENSE] =
        ctx->ws.battle_attrs[opp][NumericalPropertyIndex::DEFENSE];
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 45, rounds, {self},
                          &j251_45_copy_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(45, effect_45_copy_defense)
