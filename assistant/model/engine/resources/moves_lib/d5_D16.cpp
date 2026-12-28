 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <any>
#include <memory>
#include <vector>

namespace {

void register_once_this_round(BattleContext* ctx, State trigger, int owner, int effect_id,
                              std::vector<int> ints, EffectFn fn) {
    Effect e(effect_id, 0, owner, 1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, 1, ctx->roundCount);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

 
EffectResult effect_1670_fatigue_or_break(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int predator_bonus = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || chance < 0 || predator_bonus < 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (is_predator(ctx, owner)) {
        chance += predator_bonus;    
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    const bool landed = anomaly_triggered(r);
    if (landed) {
        return EffectResult::kOk;
    }
    (void)g_core->break_round_effects(ctx, opp);    
    return EffectResult::kOk;
}

 
EffectResult effect_833_round_end_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(self).hp > 0 && ctx->getPet(opp).hp > 0)
        g_core->drain_hp(ctx, self, opp, denom);
    return EffectResult::kOk;
}

EffectResult effect_833_undeathed_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_once_this_round(ctx, State::BATTLE_OPPONENT_DEFEAT_STATUS, self, 833,
                             {self, opp, denom}, &effect_833_round_end_drain);
    return EffectResult::kOk;
}

 
 
EffectResult effect_840_kill_bridge(BattleContext* ctx, const EffectArgs& args) {
    const int self = args.int_args[0], opp = args.int_args[1], denom = args.int_args[2];
    const int slot = ctx->on_stage[opp];
    if (ctx->getPet(opp).hp > 0 || !ctx->pet_death_notified[opp][slot]
        || ctx->last_damage_actor[opp][slot] != self) return EffectResult::kOk;
    limited_skill::watch(ctx, self, 840, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 1,
        [self, opp, denom](BattleContext* c, const BattleEvent& e) {
            if (e.actor != opp) return false;
            g_core->drain_hp(c, self, opp, denom);
            return true;
        });
    return EffectResult::kOk;
}

EffectResult effect_840_drain_next_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    register_once_this_round(ctx, State::BATTLE_OPPONENT_DEFEAT_STATUS, self, 840,
                             {self, opp, denom}, &effect_840_kill_bridge);
    return EffectResult::kOk;
}

 
EffectResult effect_1709_pink_and_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) return EffectResult::kOk;
    const int amount = max_hp_of(ctx, opp) / denom;
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, self);
     
    if (ctx->getPet(opp).hp > 0) g_core->heal_amount(ctx, self, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1670, effect_1670_fatigue_or_break);
SKILL_EFFECT(833, effect_833_undeathed_bridge);
SKILL_EFFECT(840, effect_840_drain_next_on_kill);
SKILL_EFFECT(1709, effect_1709_pink_and_heal);
