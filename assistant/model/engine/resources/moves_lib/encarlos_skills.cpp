 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <iostream>
#include "ade_d43d5761_carrier.h"
#include "common.h"
#include "limited_skill.h"
#include "use_window.h"

namespace {

constexpr int kOfficialAnomalyMax = 43;    

 
constexpr int kKingStatMap[6] = {0, 2, 1, 3, 4, 5};

bool foe_has_no_anomaly(BattleContext* ctx, int foe) {
    if (!ctx || !g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAnomalyMax; ++id) {
        if (g_core->has_active_anomaly(ctx, foe, id)) {
            return false;
        }
    }
    return true;
}

bool mover_is(BattleContext* ctx, int owner) {
    if (!ctx) {
        return false;
    }
    if (ctx->currentState == State::BATTLE_FIRST_ACTION_END
        || ctx->currentState == State::BATTLE_FIRST_BEFORE_SKILL_HIT) {
        return !ctx->is_second_mover(0) ? owner == 0 : owner == 1;
    }
    if (ctx->currentState == State::BATTLE_SECOND_ACTION_END
        || ctx->currentState == State::BATTLE_SECOND_BEFORE_SKILL_HIT) {
        if (ctx->is_second_mover(0) == ctx->is_second_mover(1)) {
            return false;
        }
        return ctx->is_second_mover(0) ? owner == 0 : owner == 1;
    }
    return false;
}

 
EffectResult encarlos_433_round_stats(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 8 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        const int stat = kKingStatMap[i];
        if (delta > 0 && g_core->stat_change) {
            g_core->stat_change(ctx, self, stat, delta);
        } else if (delta < 0 && g_core->stat_drop) {
            g_core->stat_drop(ctx, self, stat, -delta, self);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult encarlos_433_next(BattleContext* ctx, const EffectArgs& args) {
    const int self = args.int_args[0];
    if (!used_skill_this_round(ctx, self)) {
        return encarlos_433_round_stats(ctx, args);
    }
    register_window_from_now(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 433, 1,
                             args.owned_int_args,
                             &encarlos_433_round_stats);
    return EffectResult::kOk;
}

EffectResult effect_433_round_stat_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 9) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    const std::vector<int> payload{self, args.int_args[1], args.int_args[3], args.int_args[4],
                                   args.int_args[5], args.int_args[6], args.int_args[7],
                                   args.int_args[8]};
     
     
     
    encarlos_433_round_stats(ctx, EffectArgs(payload));
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 433, rounds - 1,
                                    payload, &encarlos_433_next);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_511_chance_power_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    const int denom = args.int_args[3];
    const int extra = args.int_args[4];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    int chance = pct;
    if (denom > 0) {
        const ElfPet& pet = ctx->getPet(self);
        const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
        if (max_hp > 0 && pet.hp * denom < max_hp) {
            chance += extra;
        }
    }
    if (!roll_skill_percent(*ctx, 511, 0, self, args.int_args[1], chance)) {
        return EffectResult::kOk;
    }
    const int view = ctx->ws.skill_power_view[self];
    const int power = view >= 0 ? view
                                : ctx->getPet(self)
                                      .skills[ctx->roundChoice[self][1]]
                                      .power;
    ctx->ws.skill_power_view[self] = power * 2;    
    return EffectResult::kOk;
}

 
EffectResult effect_769_no_anomaly_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (!foe_has_no_anomaly(ctx, 1 - self)) {
        return EffectResult::kOk;
    }
    ctx->grant_attack_boost(self, 769,  1, pct);    
    return EffectResult::kOk;
}

 
 
EffectResult encarlos_1040_settle(BattleContext* ctx, const EffectArgs& args) {
    const int self = args.int_args[0], foe = args.int_args[1];
     
    if (ctx->getPet(self).hp <= 0 || ctx->getPet(foe).hp <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1040, 0, self, foe, args.int_args[2])
        && anomaly_triggered(g_core->apply_anomaly(ctx, foe, args.int_args[3],
                                                   random_anomaly_duration(), self))) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        g_core->stat_change(ctx, self, i, args.int_args[4]);
    }
    return EffectResult::kOk;
}

EffectResult effect_1040_defer(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 5 || !g_core) {    
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_OPPONENT_DEFEAT_STATUS, args.int_args[0], 1040, 1,
                          std::vector<int>(args.int_args, args.int_args + 5), &encarlos_1040_settle);
    return EffectResult::kOk;
}

 
EffectResult effect_1044_drain_boosts_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0 || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx, 1 - self, self) <= 0) {
        return EffectResult::kOk;    
    }
     
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1044, rounds,
                                {self, 1 - self,  100}, &effect_set_damage_amp_extra);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1188_hit_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int denom = args.int_args[4];
    limited_skill::otherwise(ctx, self, 1188, rounds, {denom},
        [](BattleContext* c, int owner, int foe, const int* p) {
            if (!executed_skill_this_round(c, foe) || !executed_skill_is_attack(c, foe)) return;
            g_core->drain_hp(c, owner, foe, p[0]);
        });
    limited_skill::during(ctx, self, 1188, limited_skill::kAttackedEvents, rounds,
        [self, anomaly = args.int_args[3], denom](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1188)) return;
            limited_skill::responded(c, self, 1188);
            if (!anomaly_triggered(g_core->apply_anomaly(c, ev.actor, anomaly,  2, self)))
                g_core->drain_hp(c, self, ev.actor, denom);
        });
    return EffectResult::kOk;
}

 
EffectResult encarlos_1255_round_settle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 7 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int expiry = args.int_args[3];
    if (self < 0 || self > 1 || ctx->roundCount >= expiry) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < args.int_args[2]) return EffectResult::kOk;
    auto attempted = ctx->plugin_storage.find(990125501 + self);
    if (attempted == ctx->plugin_storage.end() || any_int_or(attempted->second) != ctx->roundCount)
        return EffectResult::kOk;    
    if (any_int_or(ctx->plugin_storage[990125503 + self]) == 1)
        return EffectResult::kOk;    
    ctx->plugin_storage[990125501 + self] = -1;    
    const ElfPet& foe = ctx->getPet(1 - self);
    if (foe.hp > 0 && g_core->deal_pink_damage) {
        const int max_hp = foe.numericalBase[NumericalPropertyIndex::HP];
        g_core->deal_pink_damage(ctx, 1 - self, max_hp / args.int_args[6],
                                 DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_1255_per_round_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 6 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const EffectWindowKind kind = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind(1255)
        : EffectWindowKind::InRounds;
    const int start = ctx->round_effect_start_round(self, rounds, kind);
    ctx->plugin_storage[990125501 + self] = -1;
    auto attempt = [self, pct = args.int_args[3], anomaly = args.int_args[4]](BattleContext* c) {
        if (!c || !g_core || !g_core->apply_anomaly_checked) {
            return;
        }
        auto attempted = c->plugin_storage.find(990125501 + self);
        if (attempted != c->plugin_storage.end()
            && any_int_or(attempted->second) == c->roundCount) {
            return;    
        }
        c->plugin_storage[990125501 + self] = c->roundCount;
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, 1 - self, anomaly,  2, self, pct, ChanceSource::Skill);
         
        c->plugin_storage[990125503 + self] =
            (anomaly_triggered(r))
                ? 1
                : 0;
    };
     
     
    if (ctx->roundCount >= start && ctx->roundCount < start + rounds) {
        attempt(ctx);
    }
    const int watcher_duration = std::max(1, start + rounds - ctx->roundCount);
    limited_skill::cancel(ctx, self, 1255, EventType::EVENT_SKILL_USED);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, self, ctx->roundCount, watcher_duration,  false,
        [self, start, rounds, attempt](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= start + rounds) {
                return;    
            }
            attempt(c);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self], 1255, BattleCallbackCopy::Audited);
     
    const std::vector<int> payload{self, 1 - self, start, start + rounds, 0, 0, args.int_args[5]};
    Effect e(1255, 0, self, -1, EffectArgs(payload), &encarlos_1255_round_settle);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_END, self,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 1255;
    ctx->register_skill_effect(State::BATTLE_ROUND_END, self, std::move(ce));
    return EffectResult::kOk;
}

 
EffectResult encarlos_1258_at_action_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int arm_round = args.int_args[3];
    if (self < 0 || self > 1 || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    if (!mover_is(ctx, self)) {
        return EffectResult::kOk;
    }
     
    const DamageSnapshot& dmg = ctx->resolvedDamage;
    const int dealt = (dmg.attackerId == self && dmg.defenderId == 1 - self) ? dmg.final : 0;
    if (dealt <= args.int_args[4]) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(self, ImmunityType::ANOMALY, coverage_all(),  0,
                         99,  1258,
                         false, EffectScope::ON_STAGE,
                         args.int_args[5],  1258);
    return EffectResult::kOk;
}

EffectResult effect_1258_high_damage_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{self, 1 - self, 0, ctx->roundCount,
                                   args.int_args[2], args.int_args[3]};
    for (const State st : {State::BATTLE_FIRST_ACTION_END, State::BATTLE_SECOND_ACTION_END}) {
        Effect e(1258, 0, self, -1, EffectArgs(payload), &encarlos_1258_at_action_end);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 1258;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(433, effect_433_round_stat_window);             
SKILL_EFFECT(511, effect_511_chance_power_double);           
SKILL_EFFECT(769, effect_769_no_anomaly_damage_up);          
SKILL_EFFECT(1040, effect_1040_defer);         
SKILL_EFFECT(1044, effect_1044_drain_boosts_double);         
SKILL_EFFECT(1188, effect_1188_hit_anomaly_window);          
SKILL_EFFECT(1255, effect_1255_per_round_anomaly_window);    
SKILL_EFFECT(1258, effect_1258_high_damage_anomaly_immune);  
