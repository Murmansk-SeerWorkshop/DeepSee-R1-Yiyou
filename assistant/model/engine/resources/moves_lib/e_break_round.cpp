 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "damage_conversion.h"

namespace {

 
EffectResult effect_453_break_boosts_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_915_hit_anomaly_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (!executed_skill_is_attack(ctx, self) || !roll_skill_percent(*ctx, 915, 0, self, opp, chance)) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), self);
    return EffectResult::kOk;
}

 
EffectResult effect_915_break_then_hit_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
     
    for (State st : {State::BATTLE_FIRST_ON_SKILL_HIT, State::BATTLE_SECOND_ON_SKILL_HIT}) {
        register_next_rounds_effect(ctx, st, owner, 915, rounds,
                                    {owner, opp, args.int_args[3], args.int_args[4]},
                                    &effect_915_hit_anomaly_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_979_break_then_priority_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 979, rounds,
                                {owner, opp, bonus}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
EffectResult effect_1219_break_then_damage_to_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->break_round_effects
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    damage_conversion::install_rounds(ctx, owner, 1219, ctx->roundCount + 1, 1);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(453, effect_453_break_boosts_then_anomaly)
SKILL_EFFECT(915, effect_915_break_then_hit_anomaly_window)
SKILL_EFFECT(979, effect_979_break_then_priority_up)
SKILL_EFFECT(1219, effect_1219_break_then_damage_to_heal)
