 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include <numerical-calculation/calculation.h>

namespace {

EffectResult power_double_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value < 0) {
        return EffectResult::kOk;   
    }
    view = checked_pct_mul(view.value, 100, "effect_480");   
    return EffectResult::kOk;
}

EffectResult effect_480_power_double_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 480, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 480, args,
                     "480 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 480, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(rounds > 0, 480, args, "需要 回合 > 0");
    register_round_effect(ctx, State::BATTLE_FIRST_ATTACK_DAMAGE, owner, 480, rounds,
                          {owner, target, rounds}, &power_double_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_ATTACK_DAMAGE, owner, 480, rounds,
                          {owner, target, rounds}, &power_double_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(480, effect_480_power_double_window)
