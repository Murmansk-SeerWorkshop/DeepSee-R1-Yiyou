#include "foe_bound.h"
#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
#include <cstdio>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "limited_skill.h"
#include "../mistike_runtime.h"

namespace {

 
int lock_count_of(const ElfPet& pet) {
    for (const Mark& mark : pet.marks) {
        if (mark.name == mistike_lock_name()) {
            return mark.count;
        }
    }
    return 0;
}

int opp_lock_count(BattleContext* ctx, int owner) {
    return lock_count_of(ctx->getPet(1 - owner));
}

void set_lock_count(BattleContext* ctx, int opp, int n) {
    mistike_publish_lock_slot(ctx->plugin_storage, opp, n > 0 ? ctx->on_stage[opp] : -1);
    ElfPet& pet = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (n <= 0) {
        std::erase_if(pet.marks, [](const Mark& mark) {
            return mark.name == mistike_lock_name();
        });
    } else {
        for (Mark& mark : pet.marks) {
            if (mark.name == mistike_lock_name()) {
                mark.count = n;
                mistike_publish_locks(ctx->plugin_storage, opp, n);
                mistike_sync_hit_level(ctx, opp);
                return;
            }
        }
        pet.marks.emplace_back(0, mistike_lock_name(), n);    
    }
    mistike_publish_locks(ctx->plugin_storage, opp, std::max(0, n));
    mistike_sync_hit_level(ctx, opp);
}

bool side_has_stat_drop(BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1848_drop_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (side_has_stat_drop(ctx, opp)) {
        ctx->ws.preemptive_level[owner] += 2;
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_449_conditional_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (!side_has_stat_drop(ctx, opp) || !roll_skill_percent(*ctx, 449, 0, owner, opp, chance)) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1684_lock_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp != 1-owner || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    const int epoch = ctx->round_effect_valid_id[opp];
    ctx->rule_center_.grant_carrier(opp, 1684, rounds, ctx->round_effect_start_round(owner, rounds),
                                    EffectScope::ON_STAGE, epoch);
    ctx->grant_immunity(opp, ImmunityType::STAT_DROP_LOCK, coverage_all(),  0,
                         rounds,  1684,
                         false, EffectScope::ON_STAGE,
                         0,  1684, ImmunityTier::Modern,
                        [opp, epoch](const BattleContext* b, int) {
                            return b->round_effect_valid_id[opp] == epoch;
                        });
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1428_roundly_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 10 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    constexpr int slots[] = {0, 2, 1, 3, 4, 5};   
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int delta = args.int_args[4 + i];
        if (delta < 0 && g_core->stat_drop) {
            g_core->stat_drop(ctx, opp, slots[i], -delta, owner);
        } else if (delta > 0 && g_core->stat_change) {
            g_core->stat_change(ctx, opp, slots[i], delta);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_1428_all_down_then_roundly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 10 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1428, 0, owner, opp, args.int_args[2])) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            g_core->stat_drop(ctx, opp, i, 1, owner);
        }
    }
    const int start = ctx->round_effect_start_round(owner, rounds);
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1428, rounds,
        std::vector<int>(args.int_args, args.int_args + 10), &effect_1428_roundly_drop);
    if (start == ctx->roundCount) {
        effect_1428_roundly_drop(ctx, args);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1338_all_up_maybe_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int boost = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || boost <= 0) {
        return EffectResult::kOk;
    }
    const int mult = side_has_stat_drop(ctx, opp) ? 2 : 1;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        g_core->stat_change(ctx, owner, i, boost * mult);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2076_drain_tick_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int victim = args.int_args[1];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    const int team_heal = args.int_args[5];
    if (self < 0 || self > 1 || victim < 0 || victim > 1 || denom <= 0 || low_denom <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& victim_pet = ctx->seerRobot[victim].elfPets[ctx->on_stage[victim]];
    const bool alive = victim_pet.hp > 0;
    int amount = max_hp_of(ctx, victim) / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp * low_denom < max_hp_of(ctx, self)) {
        amount *= 2;    
    }
    if (absorb_hp::take(ctx, self, victim, amount, DamageKind::PERCENT_VALUE).lost > 0 || !alive) {
        return EffectResult::kOk;
    }
     
     
     
    if (team_heal <= 0) {
        return EffectResult::kOk;
    }
    for (int slot = 0; slot < static_cast<int>(ctx->seerRobot[self].elfPets.size()); ++slot) {
        if (slot == ctx->on_stage[self]) {
            continue;
        }
        ElfPet& mate = ctx->seerRobot[self].elfPets[slot];
        if (mate.hp <= 0) {
            continue;    
        }
        int cap = mate.numericalBase[NumericalPropertyIndex::HP];
        if (cap <= 0) {
            cap = mate.hp;
        }
        mate.hp = std::min(cap, mate.hp + team_heal);
    }
    return EffectResult::kOk;
}

EffectResult effect_2076_drain_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_FIRST_SKILL_EFFECT, owner, 2076, rounds,
                          {args.int_args[0], args.int_args[1], args.int_args[2],
                           args.int_args[3], args.int_args[4], args.int_args[5]},
                          &effect_2076_drain_tick_fixed);
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, 2076, rounds,
                          {args.int_args[0], args.int_args[1], args.int_args[2],
                           args.int_args[3], args.int_args[4], args.int_args[5]},
                          &effect_2076_drain_tick_fixed);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1471_clear_then_fatigue(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (!g_core->clear_stat_boosts_as || g_core->clear_stat_boosts_as(ctx, opp, owner) <= 0)
        return EffectResult::kOk;
    if (roll_skill_percent(*ctx, 1471, 0, owner, opp, chance)) {
        const ApplyAnomalyResult r =
            g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), owner);
        landed = (anomaly_triggered(r));
    }
    if (!landed && denom > 0) {
        heal_max_hp_fraction(ctx, owner, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2148_side_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  2148,
                         false, EffectScope::TEAM,
                         count,  2148);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2211_add_locks(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int n = args.int_args[2];
    const int rounds = args.int_args[3];
    const int prio_down = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    const int cur = opp_lock_count(ctx, owner);
    const int add = std::min(n, kMistikeLockCap - cur);
    if (add > 0) {
        set_lock_count(ctx, opp, cur + add);
    }
    const int overflow = n - add;
    if (overflow > 0 && rounds > 0 && prio_down != 0) {
         
        register_next_rounds_effect(
            ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 2211, rounds,
            {owner, opp, -prio_down},
            [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                if (!c || !a.int_args || a.int_count < 3) {
                    return EffectResult::kOk;
                }
                const int victim = a.int_args[1];
                const int delta = a.int_args[2];
                if (victim < 0 || victim > 1) {
                    return EffectResult::kOk;
                }
                c->ws.preemptive_level[victim] += delta;    
                return EffectResult::kOk;
            });
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 

 
EffectResult effect_2213_resolve(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->defeat_pet) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int consumed = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || consumed <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const int value = consumed * pct / 100;
    limited_skill::watch(ctx, owner, 2213, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner, value](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner) return false;
            if (value > 0) {
                auto& pet = c->getPet(owner);
                pet.shield_bank_.add(0, value, 2213, 0);
                pet.hood_bank_.add(0, value, 2213, 0);
            }
            return true;
        });

     
     
     
    if (ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].hp <= 0) {
        self.hp = 1;
        return EffectResult::kOk;
    }
    self.hp = 0;
    g_core->defeat_pet(ctx, owner, slot,  opp, DefeatCause::HP_CONSUME);

    return EffectResult::kOk;
}

EffectResult effect_2213_self_destruct(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->defeat_pet) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int consumed = self.hp;
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2213, 0, owner,  1,
                 EffectArgs(std::vector<int>{owner, args.int_args[1], consumed, pct}),
                 &effect_2213_resolve);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2213;
        ce->once_ = true;    
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
constexpr int k2212WindowStartKey = 2212900;    
constexpr int k2212WindowRoundsKey = 2212901;   
constexpr int k2212BlockSeqKey = 2212902;       
constexpr int k2212ArmedKey = 2212903;          
constexpr int k2212EpochKey = 2212904;          

bool mistike_2212_window_active(BattleContext* ctx, int owner) {
    auto st = ctx->getPet(owner).on_stage_storage.find(k2212WindowStartKey);
    auto rd = ctx->getPet(owner).on_stage_storage.find(k2212WindowRoundsKey);
    if (st == ctx->getPet(owner).on_stage_storage.end() || rd == ctx->getPet(owner).on_stage_storage.end()) {
        return false;
    }
    const int start = any_int_or(st->second);
    const int rounds = any_int_or(rd->second);
    return ctx->roundCount >= start && ctx->roundCount < start + rounds;
}

EffectResult effect_2212_guard_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    ctx->getPet(owner).on_stage_storage[k2212WindowStartKey] =
        ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    ctx->getPet(owner).on_stage_storage[k2212WindowRoundsKey] = rounds;
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 2212, rounds, {owner},
                          [](BattleContext*, const EffectArgs&) -> EffectResult {
                              return EffectResult::kOk;    
                          });
    ctx->getPet(owner).on_stage_storage[k2212EpochKey] = ctx->round_effect_valid_id[owner];
    if (!ctx->getPet(owner).on_stage_storage.count(k2212ArmedKey)) {
        ctx->getPet(owner).on_stage_storage.emplace(k2212ArmedKey, 1);
         
        for (const EventType type : {EventType::EVENT_HIT, EventType::EVENT_SKILL_INVALID}) {
            ctx->event_center_.register_watcher(
                type, owner, ctx->roundCount,  0,  false,
                [owner, opp, threshold, anomaly](BattleContext* c, const BattleEvent& ev) {
                    if (!c || ev.actor != opp || !g_core || !g_core->apply_anomaly) {
                        return;
                    }
                    if (!mistike_2212_window_active(c, owner)) {
                        return;
                    }
                     
                    if (c->ws.skill_type_view[opp] == static_cast<int>(SkillType::Attribute)) {
                        return;
                    }
                     
                    const int idx = c->roundChoice[opp][1];
                    if (idx < 0 || idx >= static_cast<int>(c->getPet(opp).skills.size())) {
                        return;
                    }
                    if (c->getPet(opp).skills[static_cast<std::size_t>(idx)].power > threshold) {
                        return;
                    }
                     
                    const auto r = g_core->apply_anomaly(
                        c, opp, anomaly, random_anomaly_duration(), owner);
                    if (anomaly_triggered(r)) return;
                     
                     
                     
                    auto ep = c->getPet(owner).on_stage_storage.find(k2212EpochKey);
                    if (ep == c->getPet(owner).on_stage_storage.end()
                        || any_int_or(ep->second) != c->round_effect_valid_id[owner]) {
                        return;
                    }
                    c->getPet(owner).on_stage_storage[k2212BlockSeqKey] =
                        c->skill_use_seq[opp];    
                },
                WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 2212);
        }
         
         
        ctx->register_damage_effect(
            DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                auto seq = c->getPet(owner).on_stage_storage.find(k2212BlockSeqKey);
                if (seq == c->getPet(owner).on_stage_storage.end()) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (d.attackerId < 0
                    || any_int_or(seq->second) != c->skill_use_seq[d.attackerId]) {
                    return;    
                }
                c->getPet(owner).on_stage_storage.erase(seq);
                d.base = 0;
                d.afterAdd = 0;
                d.afterMul = 0;
                d.final = 0;
            });
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2214_locks_zero_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int boost_pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int locks = opp_lock_count(ctx, owner);
    if (locks <= 0) {
        return EffectResult::kOk;
    }
     
    std::vector<ChanceOption> candidates;
    ElfPet& opp_pet = ctx->getPet(opp);
    for (int i = 0; i < static_cast<int>(opp_pet.skills.size()); ++i) {
        const auto& skill = opp_pet.skills[static_cast<std::size_t>(i)];
        if (skill.type != SkillType::Attribute && skill.pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    int zeroed = 0;
    while (zeroed < locks && !candidates.empty()) {
        const int slot = choose_skill_slot(*ctx, 2214, 0, owner, opp, candidates);
        (void)g_core->pp_zero_slot(ctx, opp, slot, owner);    
        candidates.erase(std::find_if(candidates.begin(), candidates.end(),
                                      [slot](const ChanceOption& option) { return option.id == slot; }));
        ++zeroed;
    }
    if (zeroed < locks && boost_pct > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(boost_pct);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1114_break_then_zero_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    ElfPet& opp_pet = ctx->getPet(opp);
    std::vector<ChanceOption> candidates;
    for (int i = 0; i < static_cast<int>(opp_pet.skills.size()); ++i) {
        if (opp_pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    for (int k = 0; k < count && !candidates.empty(); ++k) {
        const int slot = choose_skill_slot(*ctx, 1114, 0, owner, opp, candidates);
        if (g_core->pp_zero_slot) {
             
            g_core->pp_zero_slot(ctx, opp, slot, owner);
        }
        candidates.erase(std::find_if(candidates.begin(), candidates.end(),
                                      [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_907_reverse_then_zero_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    ElfPet& opp_pet = ctx->getPet(opp);
    std::vector<ChanceOption> candidates;
    for (int i = 0; i < static_cast<int>(opp_pet.skills.size()); ++i) {
        if (opp_pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    for (int k = 0; k < count && !candidates.empty(); ++k) {
        const int slot = choose_skill_slot(*ctx, 907, 0, owner, opp, candidates);
        (void)g_core->pp_zero_slot(ctx, opp, slot, owner);    
        candidates.erase(std::find_if(candidates.begin(), candidates.end(),
                                      [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1827_defeat_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::watch(ctx, owner, 1827, EventType::EVENT_DEATH, WatcherScope::ON_STAGE, 1,
        [owner, count](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || ev.target != 1 - owner) return false;
            g_core->seal_skill(c,  owner,  ev.target,
                                1827,  true,  false,
                                count,  0,  true,
                                -1, EffectScope::ON_STAGE,
                                false,  100,
                                false);
            return true;
        });
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1848, effect_1848_drop_priority);

 
 
 
 
 
namespace {
bool mistike_decode_int(const std::any& stored, DecodedValue& out) {
    try {
        std::snprintf(out.text, sizeof(out.text), "%d", std::any_cast<int>(stored));
        return true;
    } catch (...) {
        return false;
    }
}
}   
STATE_DISPLAY_FN(4676000, "蚩庸之锁层数(方0)", mistike_decode_int);
STATE_DISPLAY_FN(4676001, "蚩庸之锁层数(方1)", mistike_decode_int);
STATE_DISPLAY_FN(4676500, "蚩庸之锁槽位(方0)", mistike_decode_int);
STATE_DISPLAY_FN(4676501, "蚩庸之锁槽位(方1)", mistike_decode_int);           
SKILL_EFFECT(449, effect_449_conditional_anomaly);       
SKILL_EFFECT(1684, effect_1684_lock_drops);              
SKILL_EFFECT(1428, effect_1428_all_down_then_roundly);   
SKILL_EFFECT(1338, effect_1338_all_up_maybe_double);     
SKILL_EFFECT(2076, effect_2076_drain_window);            
SKILL_EFFECT(1471, effect_1471_clear_then_fatigue);      
SKILL_EFFECT(2212, effect_2212_guard_window);            
SKILL_EFFECT(2148, effect_2148_side_anomaly_immune);     
SKILL_EFFECT(2211, effect_2211_add_locks);               
SKILL_EFFECT(2213, effect_2213_self_destruct);           
SKILL_EFFECT(2214, effect_2214_locks_zero_pp);           
SKILL_EFFECT(1114, effect_1114_break_then_zero_pp);      
SKILL_EFFECT(907, effect_907_reverse_then_zero_pp);      
SKILL_EFFECT(1827, effect_1827_defeat_seal);             
