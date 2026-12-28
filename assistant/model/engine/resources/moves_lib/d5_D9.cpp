 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_777_clear_then_guaranteed_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 777, rounds,
                                {owner, target,  1}, &effect_set_guaranteed_first);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(777, effect_777_clear_then_guaranteed_first);
