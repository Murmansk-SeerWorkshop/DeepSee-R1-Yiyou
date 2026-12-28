#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

constexpr int kCombatStatCount = 6;    
 
 

 
bool side_has_stat_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < kCombatStatCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
void all_stats_down(BattleContext* ctx, int target, int delta, int actor) {
    if (!ctx || !g_core || !g_core->stat_drop || delta <= 0) {
        return;
    }
    for (int i = 0; i < kCombatStatCount; ++i) {
        g_core->stat_drop(ctx, target, i, delta, actor);
    }
}

 
 
 
 
 
 
 
 
 
 
EffectResult effect_1021_boosted_damage_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    if (side_has_stat_boost(ctx, target)) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[self] += static_cast<float>(pct);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1216_reverse_boosts_full_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->stat_boost_reversal || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->stat_boost_reversal(ctx, target) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    ElfPet& pet = ctx->getPet(self);
    if (pet.hp <= 0) {
        return EffectResult::kOk;
    }
     
    g_core->heal_amount(ctx, self, max_hp_of(ctx, self));
     
    const State timing = ctx->is_second_mover(self) ? State::BATTLE_SECOND_AFTER_ACTION
                                                  : State::BATTLE_FIRST_AFTER_ACTION;
    Effect restore(1216, 0, self, 1, EffectArgs(std::vector<int>{self, ctx->on_stage[self]}),
        [](BattleContext* c, const EffectArgs& a) {
            if (!c || !a.int_args || a.int_count < 2 || !g_core || !g_core->pp_restore_slot)
                return EffectResult::kOk;
            const int side = a.int_args[0], slot = a.int_args[1];
            if (c->on_stage[side] == slot) {
                for (int j = 0; j < 5; ++j)
                    g_core->pp_restore_slot(c, side, slot, j);
            }
            return EffectResult::kOk;
        });
    auto once = std::make_unique<ContinuousEffect>(restore, timing, self, 1, ctx->roundCount);
    once->source_id_ = 1216;
    ctx->register_skill_effect(timing, self, std::move(once));
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1131_random_fixed_boosted(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const bool boosted = side_has_stat_boost(ctx, self);
     
    const int lo = boosted ? args.int_args[4] : args.int_args[2];
    const int hi = boosted ? args.int_args[5] : args.int_args[3];
    if (lo < 0 || hi < lo) {
        return EffectResult::kOk;
    }
    const int amount = choose_skill_range(*ctx, 1131, 0, self, target, lo, hi);
    if (amount > 0) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, self);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1129_chance_damage_multiplier(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int chance_arg = args.int_args[2];
    const int mult = args.int_args[3];
    if (self < 0 || self > 1 || chance_arg <= 0 || mult <= 1) {
        return EffectResult::kOk;
    }
    int chance = chance_arg;
    if (side_has_stat_boost(ctx, self)) {
        chance *= 2;
    }
    if (chance > 100) {
        chance = 100;
    }
    if (!roll_skill_percent(*ctx, 1129, 0, self, args.int_args[1], chance)) {
        return EffectResult::kOk;
    }
     
    return effect_set_damage_amp_extra(
        ctx, EffectArgs(std::vector<int>{self, args.int_args[1], (mult - 1) * 100}));
}

 
 
 
 
 
 
 
 
 
EffectResult effect_926_reverse_drops_next_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || bonus == 0) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self,  926,
                                rounds, std::vector<int>{self, 1 - self, bonus},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_928_break_then_anomaly_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  928,
                         false, EffectScope::TEAM,
                         counts,  928);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1047_anomaly_or_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    if (self < 0 || self > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1047, 0, self, target, chance)) {
        const ApplyAnomalyResult r =
            g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), self);
        if (anomaly_triggered(r)) {
            return EffectResult::kOk;    
        }
    }
    if (denom > 0 && g_core->drain_hp) {
        g_core->drain_hp(ctx, self, target, denom);    
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1215_clear_shield_then_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || delta <= 0) {
        return EffectResult::kOk;
    }
    ShieldBank& shields = ctx->getPet(target).shield_bank_;
    const int removed = shields.total();
    if (removed <= 0) {
        return EffectResult::kOk;    
    }
    shields.clear();
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, self, target, removed});
     
    const int mult = (ctx->getPet(self).hp < ctx->getPet(target).hp) ? 2 : 1;
    all_stats_down(ctx, target, delta * mult, args.int_args[0]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1130_all_stats_down_hp_lower(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || delta <= 0) {
        return EffectResult::kOk;
    }
    const int mult = (ctx->getPet(self).hp < ctx->getPet(target).hp) ? 2 : 1;
    all_stats_down(ctx, target, delta * mult, args.int_args[0]);
    return EffectResult::kOk;
}

 
    SKILL_EFFECT(1021, effect_1021_boosted_damage_amp);             
    SKILL_EFFECT(1216, effect_1216_reverse_boosts_full_restore);    
    SKILL_EFFECT(1131, effect_1131_random_fixed_boosted);           
    SKILL_EFFECT(1129, effect_1129_chance_damage_multiplier);       
    SKILL_EFFECT(926, effect_926_reverse_drops_next_priority);      
    SKILL_EFFECT(928, effect_928_break_then_anomaly_immunity);      
    SKILL_EFFECT(1047, effect_1047_anomaly_or_drain);               
    SKILL_EFFECT(1215, effect_1215_clear_shield_then_drop);         
    SKILL_EFFECT(1130, effect_1130_all_stats_down_hp_lower);        

}   
