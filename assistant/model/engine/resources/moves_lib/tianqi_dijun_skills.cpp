#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "use_window.h"
#include "limited_skill.h"

#include "../tianqi_dijun_runtime.h"
#include "../absorb.h"

namespace {

 
 
 
template <typename Fn>
inline void for_each_off_field_alive(BattleContext* ctx, int side, bool skip_protected, Fn fn) {
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[side]) {
            continue;    
        }
        ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        if (pet.hp <= 0 || ctx->is_vanished(side, slot)) {
            continue;
        }
        if (skip_protected && ctx->off_field_stats_protected(side, slot)) {
            continue;
        }
        fn(slot, pet);
    }
}

 
inline int pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
 
 
inline bool is_first_mover(BattleContext* ctx, int self) {
    if (!ctx || self < 0 || self > 1) {
        return false;
    }
    switch (ctx->preemptive_right) {
        case PreemptiveRight::SEER_ROBOT_1: return self == 0;
        case PreemptiveRight::SEER_ROBOT_2: return self == 1;
        default: return false;
    }
}

 
inline void count_alive_dead(BattleContext* ctx, int side, int& alive, int& dead) {
    alive = 0;
    dead = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->is_vanished(side, slot)) {
            continue;
        }
        if (ctx->seerRobot[side].elfPets[slot].id <= 0) {
            continue;    
        }
        ctx->seerRobot[side].elfPets[slot].hp > 0 ? ++alive : ++dead;
    }
}

 
EffectResult effect_1297_break_then_branch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
     
    if (g_core->break_round_effects(ctx, target) == BreakResult::SUCCESS
        && !anomaly_triggered(g_core->apply_anomaly(ctx, target, anomaly,
                                                    random_anomaly_duration(), self))) {
        g_core->drain_hp(ctx, self, target, denom);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1298_clear_boost_punish_off_field(BattleContext* ctx,
                                                      const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    std::vector<ChanceOption> candidates;
    for_each_off_field_alive(ctx, target,  true,
                             [&candidates](int slot, const ElfPet&) {
                                 candidates.push_back({slot, 1});
                             });
    if (candidates.empty()) {
        return EffectResult::kOk;
    }
    const int slot = choose_skill_slot(*ctx, 1298, 0, self, target, candidates);
    ElfPet& pet = ctx->seerRobot[target].elfPets[slot];
    const int dmg = pet_max_hp(pet) / 4;    
    if (dmg > 0) {
        pet.hp = std::max(1, pet.hp - dmg);    
    }
    return EffectResult::kOk;
}

 
 
 

EffectResult effect_1299_attr_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
     
    if (ctx->roundChoice[target][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[target][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(target).skills.size())
        || ctx->getPet(target).skills[static_cast<std::size_t>(idx)].type
               != SkillType::Attribute) {
        return EffectResult::kOk;
    }
    for_each_off_field_alive(ctx, self,  false, [](int, ElfPet& pet) {
        pet.hp = std::min(pet_max_hp(pet), pet.hp + 100);    
    });
    return EffectResult::kOk;
}

EffectResult effect_1299_prison_domain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    limited_skill::during(ctx, self, 1299, EventType::EVENT_TAKE_DAMAGE, 3,
        [self, target](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != target || ev.target != self || !g_core->deal_off_field_true_damage)
                return;
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) return;
            if (ev.amount >= 300) return;    
            for (int slot = 0; slot < 6; ++slot) {
                if (slot != c->on_stage[target])
                    g_core->deal_off_field_true_damage(c, target, slot, 100, self, 1);
            }
        });
     
    register_use_window<effect_1299_attr_heal_tick>(ctx, State::BATTLE_ROUND_END, self,
                                                     1299, 3, {self, target});
    return EffectResult::kOk;
}

 
constexpr int kKey1300Window = 1300000;

EffectResult effect_1300_prison_guard(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int reduce_pct = args.int_args[3];
    const int threshold = args.int_args[4];
    const int anomaly_count = args.int_args[5];
    if (self < 0 || self > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    using Win = std::pair<int, int>;    
    const int key = kKey1300Window + self;
     
    if (args.int_count == 7 && ctx->currentState == State::BATTLE_ROUND_END) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 1300, rounds,
        {self, target, rounds, reduce_pct, threshold, anomaly_count, start}, &effect_1300_prison_guard);
    const Win window{start, start + rounds};
    const auto [it, inserted] = ctx->getPet(self).on_stage_storage.try_emplace(key, window);
    if (!inserted) {
         
        std::any_cast<Win&>(it->second) = window;
        return EffectResult::kOk;
    }
     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT,
        self,
        DamageEffectCategory::MITIGATE,
        [self, reduce_pct, key](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            const auto entry = c->getPet(self).on_stage_storage.find(key);
            if (entry == c->getPet(self).on_stage_storage.end()) {
                return;
            }
            const auto* win = std::any_cast<Win>(&entry->second);
            const int rc = c->roundCount;
            if (!win || rc < win->first || rc >= win->second) {
                return;
            }
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != self || !damage.isRed || damage.final <= 0) {
                return;    
            }
            damage.reduce_general(reduce_pct);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,  0,
         false,
        [self, target, threshold, anomaly_count, key](BattleContext* wctx,
                                                     const BattleEvent& ev) {
            if (!wctx || ev.actor != target || ev.target != self || !g_core) {
                return;
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            const auto entry = wctx->getPet(self).on_stage_storage.find(key);
            if (entry == wctx->getPet(self).on_stage_storage.end()) {
                return;
            }
            const auto* win = std::any_cast<Win>(&entry->second);
            const int rc = wctx->roundCount;
            if (!win || rc < win->first || rc >= win->second) {
                return;
            }
            if (ev.amount <= threshold) {
                return;
            }
            if (g_core->attach_random_anomalies) {
                const RandomAnomalyResult r = g_core->attach_random_anomalies(
                    wctx, target, anomaly_pool_all(), anomaly_count,  100,
                    self, ChanceSource::Skill);
                if (r.landed == 0 && g_core->break_round_effects) {
                    g_core->break_round_effects(wctx, target);    
                }
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self],  1300, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
EffectResult effect_821_break_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int extra = is_first_mover(ctx, self) ? 0 : 1;    
    ctx->grant_immunity(self, ImmunityType::BREAK, coverage_all(),  0,
                         rounds + extra,  821);
    return EffectResult::kOk;
}

 
EffectResult effect_1302_all_up_maybe_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int boost = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || target < 0 || target > 1 || boost == 0) {
        return EffectResult::kOk;
    }
    const bool doubled = roll_skill_percent(*ctx, 1302, 0, self, target, pct);
    all_stats_up(ctx, self, doubled ? boost * 2 : boost);
    if (!doubled && g_core && g_core->transfer_stat_boosts) {
        g_core->transfer_stat_boosts(ctx,  target,  self);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1303_round_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self) || denom <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const bool was_full = ctx->getPet(self).hp >= max_hp;
    const bool low = 2LL * ctx->getPet(self).hp < max_hp;
    if (low) {
        const int amount = static_cast<int>(2LL * max_hp_of(ctx, target) / denom);
        absorb_hp::take(ctx, self, target, amount, DamageKind::PERCENT_VALUE);
    } else {
        g_core->drain_hp(ctx, self, target, denom);
    }
    if (was_full) {
         
        for_each_off_field_alive(ctx, self,  false, [](int, ElfPet& pet) {
            pet.hp = std::min(pet_max_hp(pet), pet.hp + 100);
        });
    }
    return EffectResult::kOk;
}

EffectResult effect_1303_round_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_cast_window<effect_1303_round_drain_tick>(ctx, st, self, 1303, 4, {self, target, 3});
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1304_ignore_def_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    auto scale = [&](NumericalPropertyIndex idx) {
        ctx->ws.battle_attrs[target][idx] =
            ctx->ws.battle_attrs[target][idx] * (100 - pct) / 100;
    };
    scale(NumericalPropertyIndex::DEFENSE);
    scale(NumericalPropertyIndex::SPECIAL_DEFENSE);
    return EffectResult::kOk;
}

EffectResult effect_1304_ignore_def(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || target < 0 || target > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT})
        register_next_rounds_effect(ctx, st, self, 1304, rounds,
                                    {self, target, pct}, &effect_1304_ignore_def_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1305_alive_heal_dead_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int per_alive = args.int_args[2];
    const int per_dead = args.int_args[3];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int alive = 0;
    int dead = 0;
    count_alive_dead(ctx, self, alive, dead);
    if (alive > 0 && per_alive > 0 && g_core->heal_amount) {
        g_core->heal_amount(ctx, self, alive * per_alive);
    }
    if (dead > 0 && per_dead > 0 && g_core->fixed_damage) {
        g_core->fixed_damage(ctx, target, dead * per_dead);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1306_low_damage_punish(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= 350) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->deal_off_field_true_damage) {
        return EffectResult::kOk;
    }
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[target]) {
            continue;    
        }
        g_core->deal_off_field_true_damage(ctx, target, slot,  100, self,
                                            1);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1307_no_ko_heal_off_field(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->seerRobot[target].elfPets[ctx->on_stage[target]].hp <= 0) {
        return EffectResult::kOk;    
    }
    for_each_off_field_alive(ctx, self,  false, [amount=args.int_args[2]](int, ElfPet& pet) {
        pet.hp = std::min(pet_max_hp(pet), pet.hp + amount);
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1308_ko_no_decay_flag(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->seerRobot[target].elfPets[ctx->on_stage[target]].hp > 0) {
        return EffectResult::kOk;    
    }
    dijun_rt(ctx->getPet(self).soulmark_storage).next_entry_no_decay = true;
    return EffectResult::kOk;
}

 
EffectResult effect_505_crit_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const DamageSnapshot& damage = ctx->resolvedDamage;
    if (damage.attackerId != self || !damage.isCrit || damage.final <= 0) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, self, damage.final * pct / 100);
    return EffectResult::kOk;
}

 
EffectResult effect_1208_reversal_then_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->stat_reversal || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx,  self,  target,  1208,
                        false,  true,
                        count,  0,  false,  
                        -1, EffectScope::ON_STAGE,  true,
                        100,  false);
    return EffectResult::kOk;
}

 
EffectResult effect_1315_chance_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1315, 0, self, args.int_args[1], pct)) {
        ctx->ws.must_crit[self] = true;    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1316_first_random_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int count = args.int_args[2];
    const int delta = args.int_args[3];
    if (self < 0 || self > 1 || count <= 0 || delta == 0) {
        return EffectResult::kOk;
    }
    if (!is_first_mover(ctx, self)) {
        return EffectResult::kOk;    
    }
     
    int slots[BattleContext::kAbilityLevelSlotCount];
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        slots[i] = i;
    }
    const int picks = std::min(count, BattleContext::kAbilityLevelSlotCount);
    for (int i = 0; i < picks; ++i) {
        const int j = choose_skill_range(*ctx, 1316, 0, self, self,
                                         i, BattleContext::kAbilityLevelSlotCount - 1);
        const int tmp = slots[i];
        slots[i] = slots[j];
        slots[j] = tmp;
        g_core->stat_change(ctx, self, slots[i], delta);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1317_second_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (!acted_second(ctx, self)) {
        return EffectResult::kOk;    
    }
    heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(505, effect_505_crit_heal);                     
SKILL_EFFECT(821, effect_821_break_immune);                  
SKILL_EFFECT(1208, effect_1208_reversal_then_seal);          
SKILL_EFFECT(1297, effect_1297_break_then_branch);           
SKILL_EFFECT(1298, effect_1298_clear_boost_punish_off_field);   
SKILL_EFFECT(1299, effect_1299_prison_domain);               
SKILL_EFFECT_AUDITED(1300, effect_1300_prison_guard);                
SKILL_EFFECT(1302, effect_1302_all_up_maybe_double);         
SKILL_EFFECT(1303, effect_1303_round_drain);                 
SKILL_EFFECT(1304, effect_1304_ignore_def);                  
SKILL_EFFECT(1305, effect_1305_alive_heal_dead_fixed);       
SKILL_EFFECT(1306, effect_1306_low_damage_punish);           
SKILL_EFFECT(1307, effect_1307_no_ko_heal_off_field);        
SKILL_EFFECT(1308, effect_1308_ko_no_decay_flag);            
SKILL_EFFECT(1315, effect_1315_chance_crit);                 
SKILL_EFFECT(1316, effect_1316_first_random_up);             
SKILL_EFFECT(1317, effect_1317_second_heal);                 
