 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "ade_d43d5761_carrier.h"
#include "use_window.h"
#include "limited_skill.h"
#include "../absorb.h"

namespace {

 
 
 
 
EffectResult effect_584_write_bonus(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int permille = args.int_args[2];
    if (self < 0 || self > 1 || permille <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->ws.instant_kill_permille_bonus[self] = permille;
    return EffectResult::kOk;
}

EffectResult effect_skill_584(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
     
     
    const EffectWindowKind window = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind(584)
        : EffectWindowKind::InRounds;
    if (ctx->round_effect_start_round(self, rounds, window) == ctx->roundCount) {
        ctx->ws.instant_kill_permille_bonus[self] = pct * 10;    
    }
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 584, rounds,
                          {self, 1 - self, pct * 10}, &effect_584_write_bonus);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_skill_803(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 7) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int heal_denom = args.int_args[4];
    const int cap_rounds = args.int_args[5];
    const int cap_value = args.int_args[6];
    if (self < 0 || self > 1 || target < 0 || target > 1 || cap_value <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 803, 0, self, target, chance)
        && g_core && g_core->apply_anomaly) {
        const auto r = g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), self);
         
        if (anomaly_triggered(r)) return EffectResult::kOk;
    }
    heal_max_hp_fraction(ctx, self, heal_denom);
    const int start = ctx->round_effect_start_round(self, cap_rounds, EffectWindowKind::InRounds);
    const int expire = start + cap_rounds;
    ctx->register_damage_effect(
        DamagePhase::CAP, self, DamageEffectCategory::MITIGATE,
        [self, start, expire, cap_value](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || d.final <= 0) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            const int attacker = d.attackerId;
            if (attacker >= 0 && attacker <= 1) {
                const auto& cred = c->ws.attack_credential[attacker];
                if (cred.valid && cred.ignore_damage_limit) {
                    return;    
                }
            }
            if (d.final > cap_value) {
                d.final = cap_value;
            }
        });
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1647_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int true_dmg = args.int_args[3];
    if (!used_skill_this_round(ctx, self) || denom <= 0) {
        return EffectResult::kOk;
    }
     
    const bool low = 1LL * ctx->getPet(self).hp * args.int_args[4] < max_hp_of(ctx, self);
     
    const int amount = static_cast<int>((low ? 2LL : 1LL) * max_hp_of(ctx, target) / denom);
    const auto taken = absorb_hp::take(ctx, self, target, amount, DamageKind::PERCENT_VALUE);
    if (true_dmg > 0 && taken.immune && ctx->getPet(target).hp > 0 && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, true_dmg, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_skill_1647(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int true_dmg = args.int_args[5];
    if (self < 0 || self > 1 || target < 0 || target > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_cast_window<effect_1647_drain_tick>(ctx, st, self, 1647, rounds, {self, target, denom, true_dmg, args.int_args[4]});
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_skill_2296(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->raise_max_hp_flat) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int self_max = max_hp_of(ctx, self);
    int best_slot = -1;
    int best_max = 0;
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[target].elfPets[slot];
        if (ctx->is_vanished(target, slot) || pet.hp <= 0) {
            continue;    
        }
        const int cap = pet.numericalBase[NumericalPropertyIndex::HP];
        if (best_slot < 0 || cap < best_max) {
            best_slot = slot;
            best_max = cap;
        }
    }
    if (best_slot < 0 || best_max >= self_max) {
        return EffectResult::kOk;    
    }
    const int raised = self_max - best_max;
    g_core->raise_max_hp_flat(ctx, target, best_slot, raised);
    ElfPet& pet = ctx->seerRobot[target].elfPets[best_slot];
    const int new_max = pet.numericalBase[NumericalPropertyIndex::HP];
    pet.hp = std::min(new_max, pet.hp + raised);    
     
    const int cut = std::min(raised, 50);
    const NumericalPropertyIndex kStats[5] = {
        NumericalPropertyIndex::PHYSICAL_ATTACK, NumericalPropertyIndex::SPECIAL_ATTACK,
        NumericalPropertyIndex::DEFENSE,         NumericalPropertyIndex::SPECIAL_DEFENSE,
        NumericalPropertyIndex::SPEED,
    };
    for (const NumericalPropertyIndex idx : kStats) {
        pet.numericalBase[idx] = std::max(1, pet.numericalBase[idx] - cut);
         
        pet.numericalProperties[idx] = std::max(1, pet.numericalProperties[idx] - cut);
    }
    if (best_slot == ctx->on_stage[target]) {
         
        for (const NumericalPropertyIndex idx : kStats) {
            ctx->ws.battle_attrs[target][idx] = pet.numericalBase[idx];
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_skill_2017(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) return EffectResult::kOk;
    const int self = args.int_args[0], target = args.int_args[1];
    if (self < 0 || self > 1 || target != 1 - self) return EffectResult::kOk;
     
    auto suppress = [self, target](BattleContext* b) {
        register_next_rounds_effect(b, State::BATTLE_FIRST_MOVE_RIGHT, self, 2017, 1,
            {target}, [](BattleContext* battle, const EffectArgs& a) {
                battle->ws.priority_nullified[a.int_args[0]] = true;
                return EffectResult::kOk;
            });
    };
    if (ctx->getPet(target).hp <= 0) {
        suppress(ctx);
    } else {
        limited_skill::watch(ctx, self, 2017, EventType::EVENT_DEATH, WatcherScope::ON_STAGE, 1,
            [self, target, suppress](BattleContext* c, const BattleEvent& death) {
                if (death.actor != self || death.target != target) return false;
                suppress(c);
                return true;
            });
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(584, effect_skill_584)
SKILL_EFFECT(803, effect_skill_803)
SKILL_EFFECT(1647, effect_skill_1647)
SKILL_EFFECT(2296, effect_skill_2296)
SKILL_EFFECT(2017, effect_skill_2017)
