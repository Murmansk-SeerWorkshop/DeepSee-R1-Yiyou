 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j252_56_copy_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 2; ++i) {
        ctx->ws.view_elementalAttributes[self][i] =
            ctx->ws.view_elementalAttributes[opp][i];
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_56_copy_element(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 56, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 56, args,
                     "56 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     56, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(rounds > 0, 56, args, "需要 回合 > 0");
     
     
    j252_56_copy_tick(ctx, EffectArgs(std::vector<int>{self, opp}));
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 56, rounds,
                          {self, opp}, &j252_56_copy_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(56, effect_56_copy_element)
