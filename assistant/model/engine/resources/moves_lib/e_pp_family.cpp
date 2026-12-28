 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_598_prob_restore_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 598, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 598, args,
                     "598 布局=[owner,占位,prob,points]（int_count>=4）");
    const int owner = args.int_args[0];
    const int prob = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 598, args, "owner 越界");
    EFFECT_ARG_GUARD(points > 0, 598, args, "points 应为正");
    if (!g_core || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 598, 0, owner, owner, prob)) {
        return EffectResult::kOk;    
    }
     
    const State st = ctx->is_second_mover(owner) ? State::BATTLE_SECOND_AFTER_ACTION
                                                 : State::BATTLE_FIRST_AFTER_ACTION;
    register_round_effect(ctx, st, owner, 598, 1, {owner, points},
        [](BattleContext* c, const EffectArgs& a) {
            g_core->pp_restore(c, a.int_args[0], a.int_args[1], false);
            return EffectResult::kOk;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(598, effect_598_prob_restore_pp);
