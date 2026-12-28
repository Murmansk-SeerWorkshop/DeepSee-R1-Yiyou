 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_1782_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).shield_bank_.total() > 0) {
        ctx->ws.preemptive_level[owner] += 2;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1870_hood_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hood_bank_.total() <= 0) {
        return EffectResult::kOk;    
    }
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

 
EffectResult effect_1962_break_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    g_core->break_round_effects(ctx, target);
    return EffectResult::kOk;
}

EffectResult effect_1963_clear_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->clear_stat_boosts(ctx, target);
    return EffectResult::kOk;
}

 
EffectResult effect_1962_break_if_not_defeated(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 1962, 1, {owner, target},
                              &effect_1962_break_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1963_clear_if_not_defeated(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 1963, 1, {owner, target},
                              &effect_1963_clear_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1782, effect_1782_priority_tick);
SKILL_EFFECT(1870, effect_1870_hood_double);
SKILL_EFFECT(1962, effect_1962_break_if_not_defeated);
SKILL_EFFECT(1963, effect_1963_clear_if_not_defeated);
