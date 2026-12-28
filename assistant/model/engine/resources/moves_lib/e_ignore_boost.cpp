 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_ignore_boost_this_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
     
    ctx->ws.boost_pierced[target] = true;
    return EffectResult::kOk;
}

 
 
EffectResult effect_486_pierce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.boost_pierced[target] = true;
    return EffectResult::kOk;
}

 
EffectResult effect_486_ignore_speed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) return EffectResult::kOk;
    const int owner = args.int_args[0], target = args.int_args[1];
    if (!used_skill_this_round(ctx, owner)) return EffectResult::kOk;
    auto& ws = ctx->ws;
    const auto stat = NumericalPropertyIndex::SPEED;
    ws.speed_ignore_points[target] += ws.getTempAbilityValue(target, stat) -
                                      ws.getTempAbilityValue(target, stat, true);
    return EffectResult::kOk;
}

 
EffectResult effect_486_ignore_boost_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 486, rounds,
                                {owner, target}, &effect_486_ignore_speed);
     
     
     
    for (State st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        register_next_rounds_effect(ctx, st, owner, 486, rounds, {owner, target},
                                    &effect_486_pierce_tick);
    }
    return EffectResult::kOk;
}

}   

 
EffectResult effect_195_ignore_boost_this_hit(BattleContext* ctx, const EffectArgs& args) {
    return effect_ignore_boost_this_hit(ctx, args);
}
EffectResult effect_494_ignore_boost_this_hit(BattleContext* ctx, const EffectArgs& args) {
    return effect_ignore_boost_this_hit(ctx, args);
}

SKILL_EFFECT(195, effect_195_ignore_boost_this_hit)
SKILL_EFFECT(494, effect_494_ignore_boost_this_hit)
SKILL_EFFECT(486, effect_486_ignore_boost_window)
