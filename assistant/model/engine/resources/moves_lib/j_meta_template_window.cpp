 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
EffectResult j319_730_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 9 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[1];
    const int r0 = args.int_args[2];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->roundCount <= r0 || ctx->roundCount > r0 + rounds) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[3 + i];
        if (delta == 0) {
            continue;
        }
         
        (void)g_core->stat_change(ctx, owner, kStatMap[i], delta);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_730_per_round_sixslot_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 730, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 730, args,
                     "730 布局=[owner,target,rounds,六槽×6]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 730, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 730, args, "需要 回合数 > 0");
     
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_END, owner, 730, rounds,
                                {owner, rounds, ctx->roundCount, args.int_args[3],
                                 args.int_args[4], args.int_args[5], args.int_args[6],
                                 args.int_args[7], args.int_args[8]},
                                &j319_730_tick);
    return EffectResult::kOk;
}

}   

 
 
SKILL_EFFECT(730, effect_730_per_round_sixslot_window)
