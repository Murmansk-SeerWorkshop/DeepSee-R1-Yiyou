 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j222_1566_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->stat_boost_reversal || !args.int_args
        || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_boost_reversal(ctx, opp);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1566_each_round_end_reverse_boosts(BattleContext* ctx,
                                                       const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1566, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1566, args,
                     "1566 布局=[owner,target,rounds]（args_num=1）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1566,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (rounds > 0) {
        register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1566, rounds, {owner, opp},
                              &j222_1566_round_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1566, effect_1566_each_round_end_reverse_boosts)
