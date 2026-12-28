 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j232_1042_round_purge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    if (opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->clear_stat_boosts(ctx, opp);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1042_purge_boosts_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1042, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1042, args,
                     "1042 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1042, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1042, args, "需要 回合 > 0");
    if (!g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int start_round = register_round_effect(
        ctx, State::BATTLE_ROUND_START, owner, 1042, rounds, {owner, opp},
        &j232_1042_round_purge);
     
    if (start_round == ctx->roundCount) {
        (void)g_core->clear_stat_boosts(ctx, opp);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1042, effect_1042_purge_boosts_window)
