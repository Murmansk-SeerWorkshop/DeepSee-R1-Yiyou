#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "limited_skill.h"
#include "use_window.h"
#include <effects/burn_perception.h>
#include "../burn_trio_runtime.h"
#include "../gelaorui_runtime.h"

namespace {

constexpr int kBurnId = static_cast<int>(AbnormalStatusId::Burn);
constexpr int kBoilId = static_cast<int>(AbnormalStatusId::Boil);

 
 
inline int pet_max_hp_of(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
inline bool has_real_status(const BattleContext* ctx, int side, int status_id) {
    if (!ctx || side < 0 || side > 1 || status_id < 0
        || status_id > kOfficialAbnormalStatusMaxId) {
        return false;
    }
    return ctx->roundCount < ctx->abnormal_status_end_round[side][status_id];
}

 
 
inline int acting_side_of_bucket(const BattleContext* ctx) {
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    return ctx->currentState == State::BATTLE_SECOND_AFTER_ACTION ? 1 - first : first;
}

bool either_side_has_any_anomaly(BattleContext* ctx) {
    if (!ctx) {
        return false;
    }
    for (int side = 0; side < 2; ++side) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (ctx->roundCount < ctx->abnormal_status_end_round[side][id]) {
                return true;
            }
        }
    }
    return false;
}

 

 
EffectResult effect_136_miss_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const int max_hp = pet_max_hp_of(self);
    if (max_hp - self.hp > 0) {
        g_core->heal_amount(ctx, owner, max_hp / denom);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_533_clear_both_stats(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    for (int side = 0; side < 2; ++side) {
        if (g_core->clear_stat_boosts) {
            g_core->clear_stat_boosts_as(ctx, side, args.int_args[0]);
        }
        if (g_core->clear_stat_drops) {
            g_core->clear_stat_drops(ctx, side);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_164_take_hit_status(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int status = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 164, limited_skill::kAttackedEvents, rounds,
        [owner, chance, status](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, owner, 164)
                || !roll_skill_percent(*c, 164, 0, owner, 1 - owner, chance)) {
                return;
            }
            if (g_core && g_core->apply_anomaly) {
                g_core->apply_anomaly(c, 1 - owner, status, random_anomaly_duration(), owner);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult effect_986_first_amp_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct == 0 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    int(&slots)[4] = ctx->ws.damage_add_extra_mul[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1187_status_or_break(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (roll_skill_percent(*ctx, 1187, 0, owner, target, chance)) {
        landed = anomaly_triggered(g_core->apply_anomaly(ctx, target, status,
                                                      random_anomaly_duration(), owner));
    }
    if (!landed && g_core->break_round_effects) {
        g_core->break_round_effects(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
constexpr int kMiwenFixedDrain = 205903;
void miwen_fixed_drain(BattleContext* ctx, int owner, int target, int amount) {
    absorb_hp::take(ctx, owner, target, amount, DamageKind::FIXED);
}

EffectResult effect_837_growing_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int growth = args.int_args[3];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || base <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(target);
    if (foe.hp <= 0) {
        return EffectResult::kOk;
    }
     
    const int bonus = miwen_drain_bonus(self);
    miwen_set_drain_bonus(self, std::min(bonus + growth, std::max(0, cap - base)));
    const int amount = std::min(base + bonus, cap);
    miwen_fixed_drain(ctx, owner, target, amount);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2059_immune_then_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2];
    const int drain = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::ANOMALY), coverage_all(),  0,
         0, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  counts,
         2059);
     
     
     
    miwen_set_immune_remain(ctx->getPet(owner), counts);
     
    auto& host = ctx->getPet(owner);
    host.on_stage_storage[kMiwenFixedDrain] = drain;
     
     
    const int watcher_key = 205901 + owner;
    if (ctx->plugin_storage.count(watcher_key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[watcher_key] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_IMMUNED, owner, ctx->roundCount,  0,
         false,
        [owner, target](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
            ElfPet& host = c->getPet(owner);
            const int remain = miwen_immune_remain(host);
            if (remain <= 0) {
                return;    
            }
            miwen_set_immune_remain(host, remain - 1);
            if (auto it = host.on_stage_storage.find(kMiwenFixedDrain); it != host.on_stage_storage.end())
                miwen_fixed_drain(c, owner, target, std::any_cast<int>(it->second));
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_786_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    g_core->attach_random_anomalies(ctx, target, anomaly_pool_all(), count,
                                     100, owner,
                                    ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_993_all_stats_burn_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, delta);
     
     
    const bool check_paralysis = ctx->getPet(owner).soulMark.id == kGlaMarkId
        && status == static_cast<int>(AbnormalStatusId::Paralysis)
        && gla_cai_get(g_core, ctx, 1 - owner) > 0;
    if (status == kBurnId ? is_burn_effective(ctx, 1 - owner)
        : check_paralysis ? has_real_status(ctx, 1 - owner, status)
                          : g_core->has_active_anomaly(ctx, 1 - owner, status)) {
        all_stats_up(ctx, owner, delta);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_881_weak_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            ctx->ws.preemptive_level[owner] += 3;
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_733_reversal_then_status(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_reversal
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) == StatReversalResult::REVERSED) {
        g_core->apply_anomaly(ctx, target, status, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1604_restore_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || !roll_skill_percent(*ctx, 1604, 0, owner, owner, chance)) {
        return EffectResult::kOk;
    }
    for (Skills& s : ctx->getPet(owner).skills) {
        if (s.pp >= 0) {
            s.pp = std::min(s.maxPP, s.pp + amount);
        }
    }
    return EffectResult::kOk;
}

 

 
EffectResult effect_636_clear_boost_then_status(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts && g_core->clear_stat_boosts(ctx, target) > 0) {
        g_core->apply_anomaly(ctx, target, status, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1148_random_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int low = args.int_args[2];
    const int high = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || low <= 0 || high < low) {
        return EffectResult::kOk;
    }
    const int amount = choose_skill_range(*ctx, 1148, 0, owner, target, low, high, ChanceSingleton::SkipDraw);
    (void)absorb_hp::take(ctx, owner, target, amount, DamageKind::FIXED);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_108_hit_by_attack_burn(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, rounds,
         false,
        [owner, chance](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
            const bool red_attack =
                ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
            if (!red_attack || !roll_skill_percent(*c, 108, 0, owner, 1 - owner, chance)) {
                return;
            }
            if (g_core && g_core->apply_anomaly) {
                g_core->apply_anomaly(c, 1 - owner, kBurnId, random_anomaly_duration(), owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_96_burn_power_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!is_burn_effective(ctx, 1 - owner)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_663_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int chance = args.int_args[3], status = args.int_args[4];
    limited_skill::during(ctx, owner, 663, EventType::EVENT_SKILL_USED, rounds,
        [owner, chance, status](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - owner || ev.used_attribute) return;
            g_core->apply_anomaly_checked(c, ev.actor, status, random_anomaly_duration(),
                                          owner, chance, ChanceSource::Skill);
        });
    return EffectResult::kOk;
}

 
void cap_after_attribute(BattleContext* ctx, int owner, int next_rounds, int cap) {
     
    const int start = ctx->roundCount + 1;
    const int expire = start + next_rounds;
    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [owner, start, expire, cap](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            const int attacker = d.attackerId;
            if (attacker >= 0 && attacker <= 1
                && c->ws.attack_credential[attacker].ignore_damage_limit) {
                return;    
            }
            if (d.final > cap) {
                d.final = cap;
            }
        });
}

EffectResult effect_800_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int duration = args.int_args[3], cap = args.int_args[4];
    limited_skill::during(ctx, owner, 800, EventType::EVENT_SKILL_USED, rounds,
        [owner, duration, cap](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1-owner && ev.used_attribute && duration > 0 && cap > 0)
                cap_after_attribute(c, owner, duration, cap);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1168_all_stats_anomaly_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, delta);
    if (either_side_has_any_anomaly(ctx)) {
        all_stats_up(ctx, owner, delta);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_615_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[1];
    const int denom = args.int_args[2];
    if (acting_side_of_bucket(ctx) != owner || !used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const int max_hp = pet_max_hp_of(self);
    const int lost = max_hp - self.hp;
    if (lost <= 0) {
        return EffectResult::kOk;
    }
    if (self.hp * denom < max_hp) {
        g_core->heal_amount(ctx, owner, lost);    
    } else {
        g_core->heal_amount(ctx, owner, std::min(amount, lost));
    }
    return EffectResult::kOk;
}

EffectResult effect_615_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{owner, args.int_args[3], args.int_args[4]};
    register_round_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 615, rounds, tick_args,
                          &effect_615_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 615, rounds, tick_args,
                          &effect_615_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1032_break_then_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->break_round_effects
        || g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    if (g_core->seal_skill) {
        ctx->grant_skill_invalid(owner, target, -1, 1032, SealKind::SEAL_ATTACK, 0, rounds, false,
                                 EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    }
    return EffectResult::kOk;
}

 
EffectResult settle_1845(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per = args.int_args[2];
    const int extra = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || per <= 0) {
        return EffectResult::kOk;
    }
    const int dealt = ctx->ws.round_taken_attack_damage[target] - args.int_args[4];
    if (dealt <= 0 || ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;
    }
    const int amount = dealt / per * extra;
    if (amount > 0) {
        g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1845_loss_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count >= 4 && args.int_args[2] > 0, 1845, args, "损失单位、固伤");
    int owner = args.int_args[0];
    State phase = ctx->is_second_mover(owner) ? State::BATTLE_SECOND_AFTER_ACTION
                                             : State::BATTLE_FIRST_AFTER_ACTION;
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 1845, args, "行动双方");
    EffectArgs bound(std::vector<int>{owner, target, args.int_args[2], args.int_args[3],
                                      ctx->ws.round_taken_attack_damage[target]});
    Effect fx(1845, 0, owner, 1, std::move(bound), &settle_1845);
    auto ce = std::make_unique<ContinuousEffect>(fx, phase, owner, 1, ctx->roundCount);
    ce->once_ = true;
    ctx->register_skill_effect(phase, owner, std::move(ce));
    return EffectResult::kOk;
}

 
EffectResult effect_1853_hood_with_burst(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int value = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || value <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).hood_bank_.add( 0, value,  1853,
                                       0);
     
     
    const int watcher_key = kZhiyanHoodWatcherKey + owner;
    const int fired_key = kZhiyanHoodBreakFiredKey + owner;
    ctx->plugin_storage[fired_key] = 0;
     
    if (ctx->getPet(owner).on_stage_storage.emplace(watcher_key, 1).second) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_SHIELD_BROKEN, owner, ctx->roundCount,  0,
             false,
            [owner, target, denom, fired_key](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner) {
                    return;
                }
                auto it = c->plugin_storage.find(fired_key);
                if (it == c->plugin_storage.end() || any_int_or(it->second) != 0) {
                    return;    
                }
                if (c->getPet(owner).hood_bank_.quantity_of(1853) > 0) {
                    return;    
                }
                it->second = 1;
                if (g_core && g_core->deal_pink_damage) {
                    g_core->deal_pink_damage(c, target,
                                             pet_max_hp_of(c->getPet(target)) / denom,
                                             DamageKind::PERCENT_VALUE, owner);   
                }
            },
            WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner]);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1355_crit_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
     
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::ANOMALY), coverage_all(),  0,
         0, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  counts,
         1355);
    return EffectResult::kOk;
}

 
EffectResult effect_2054_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[1];
    if (owner < 0 || owner > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    DamageSnapshot& d = ctx->resolvedDamage;
    if (d.attackerId != owner || !d.isRed || !d.isCrit) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::ANOMALY), coverage_all(),  0,
         0, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  counts,
         2054);
    return EffectResult::kOk;
}

EffectResult effect_2054_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int counts = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{owner, counts};
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_ATTACK_DAMAGE, owner, 2054, rounds,
                                tick_args, &effect_2054_tick);
    register_next_rounds_effect(ctx, State::BATTLE_SECOND_ATTACK_DAMAGE, owner, 2054, rounds,
                                tick_args, &effect_2054_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1115_clear_drops_then_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_drops || g_core->clear_stat_drops(ctx, owner) <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->seal_skill) {
        g_core->seal_skill(ctx,  owner,  target,  1115,
                            false,  true,  counts,
                            0,  false,
                            -1, EffectScope::ON_STAGE,  false,
                            100,  false);
    }
    return EffectResult::kOk;
}

 
 
 
constexpr int k1378TickRoundKey = 990137801;
EffectResult effect_1378_deltas_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 7 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    std::any& ticked = ctx->getPet(owner).on_stage_storage[k1378TickRoundKey];
    if (any_int_or(ticked, -1) == ctx->roundCount) {
        return EffectResult::kOk;
    }
    ticked = ctx->roundCount;
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[1 + i];
        if (delta != 0) {
            g_core->stat_change(ctx, owner, i, delta);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_1378_all_stats_chance_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 11) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    const int chance = args.int_args[3];
    const int rounds = args.int_args[4];
    if (owner < 0 || owner > 1 || delta == 0 || rounds <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, delta);
    if (roll_skill_percent(*ctx, 1378, 0, owner, owner, chance)) {
        all_stats_up(ctx, owner, delta);
        return EffectResult::kOk;
    }
    std::vector<int> tick_args{owner, args.int_args[5], args.int_args[6], args.int_args[7],
                               args.int_args[8], args.int_args[9], args.int_args[10]};
     
     
    effect_1378_deltas_tick(ctx, EffectArgs(tick_args));
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1378, rounds - 1,
                                std::move(tick_args), &effect_1378_deltas_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_619_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int down = args.int_args[1];
    const int start = args.int_args[2];
    const int expire = args.int_args[3];
    if (owner < 0 || owner > 1 || down == 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start || ctx->roundCount >= expire) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[1 - owner] -= down;
    return EffectResult::kOk;
}

EffectResult effect_619_opp_priority_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || down == 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    const std::vector<int> tick_args{owner, down, start, start + rounds};
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 619, rounds,
                                tick_args, &effect_619_tick);
    return EffectResult::kOk;
}

 

 
EffectResult effect_1606_reversal_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_reversal
        || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) == StatReversalResult::REVERSED) {
        g_core->drain_hp(ctx, owner, target, denom);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1061_boost_reversal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_boost_reversal) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int boosted[6]{};
    for (int i = 0; i < 6; ++i) {
        boosted[i] = std::max(0, ctx->ability_levels[target][i]);
    }
    const StatReversalResult r = g_core->stat_boost_reversal(ctx, target);
    if (r == StatReversalResult::REVERSED && g_core->stat_change) {
        for (int i = 0; i < 6; ++i) {
            if (boosted[i] > 0) {
                g_core->stat_change(ctx, owner, i, boosted[i]);
            }
        }
        return EffectResult::kOk;
    }
     
    if (g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2240_dispel_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
     
     
    if (g_core->dispel_active_anomalies(ctx, owner) > 0) {
         
        auto& power = ctx->ws.skill_power_view[owner];
        if (power.value > 0) {
            const double boosted = (power.value + power.fraction) * (100 + pct) / 100;
            power = static_cast<int>(boosted);
            power.fraction = boosted - power.value;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2418_invalid_shield_hood(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int value = pet_max_hp_of(ctx->getPet(1 - owner)) / 3;
    if (value <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    self.shield_bank_.add( 0, value,  2418,  0);
    self.hood_bank_.add( 0, value,  2418,  0);
    return EffectResult::kOk;
}

 
EffectResult effect_1605_chance_status(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !roll_skill_percent(*ctx, 1605, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, target, status, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_783_boost_lost_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 783, EventType::EVENT_STAT_BOOSTS_LOST, rounds,
        [owner, target, denom](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || !g_core->deal_pink_damage) return;
            const int amount = pet_max_hp_of(c->getPet(target)) / denom;
            g_core->deal_pink_damage(c, target, amount, DamageKind::PERCENT_VALUE, owner);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1676_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[1];
    const int status = args.int_args[2];
    const int up = args.int_args[3];
    if (acting_side_of_bucket(ctx) != owner || !used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (roll_skill_percent(*ctx, 1676, 0, owner, 1 - owner, chance)) {
        landed = anomaly_triggered(g_core->apply_anomaly(ctx, 1 - owner, status,
                                                      random_anomaly_duration(), owner));
    }
    if (!landed && up != 0) {
        all_stats_up(ctx, owner, up);
    }
    return EffectResult::kOk;
}

EffectResult effect_1676_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{owner, args.int_args[3], args.int_args[4], args.int_args[5]};
    register_window_from_now(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1676, rounds, tick_args,
                          &effect_1676_tick);
    register_window_from_now(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1676, rounds, tick_args,
                          &effect_1676_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1674_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->drain_hp
        || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[1];
    const int true_amount = args.int_args[2];
    const int opp = 1 - owner;
    if (acting_side_of_bucket(ctx) != owner || !used_skill_this_round(ctx, owner) || denom <= 0) {
        return EffectResult::kOk;
    }
    const auto taken = absorb_hp::take(ctx, owner, opp, max_hp_of(ctx, opp) / denom,
                                       DamageKind::PERCENT_VALUE);
    if (taken.immune && ctx->getPet(opp).hp > 0) {
        g_core->deal_true_damage(ctx, opp, true_amount, owner);    
    }
    return EffectResult::kOk;
}

EffectResult effect_1674_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{owner, args.int_args[3], args.int_args[4]};
    register_cast_window<effect_1674_tick>(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1674, rounds, tick_args);
    register_cast_window<effect_1674_tick>(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1674, rounds, tick_args);
    return EffectResult::kOk;
}

 
EffectResult effect_2199_hood_status(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
     
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !roll_skill_percent(*ctx, 2199, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    const bool any_hood = !ctx->getPet(0).hood_bank_.empty()
                       || !ctx->getPet(1).hood_bank_.empty();
    if (!any_hood) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, target, status, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
EffectResult effect_909_first_status_or_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int fixed = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (!acting_side_is_first(ctx)) return EffectResult::kOk;
    if (roll_skill_percent(*ctx, 909, 0, owner, target, chance) && g_core->apply_anomaly) {
        landed = anomaly_triggered(g_core->apply_anomaly(ctx, target, status,
                                                      random_anomaly_duration(), owner));
    }
    if (!landed && fixed > 0 && g_core->fixed_damage) {
        g_core->fixed_damage(ctx, target, fixed);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_919_second_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0
        || acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    ctx->grant_skill_invalid(owner, target, -1, 919, SealKind::SEAL_ATTRIBUTE, 0, rounds, true,
                                 EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    return EffectResult::kOk;
}

 
EffectResult effect_2105_vanish_first_dead(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->vanish_spirit) {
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
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[target]) {
            continue;
        }
        const ElfPet& pet = ctx->seerRobot[target].elfPets[slot];
        if (pet.hp <= 0 && pet.numericalBase[NumericalPropertyIndex::HP] > 0) {
            g_core->vanish_spirit(ctx, target, slot, owner);
            return EffectResult::kOk;    
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1959_break_burn_or_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS)
        return EffectResult::kOk;
    if (!anomaly_triggered(g_core->apply_anomaly_checked(
            ctx, target, status, random_anomaly_duration(), owner, chance, ChanceSource::Skill))) {
        amp_extra(ctx, owner, 100);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2419_healmod_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    const int pct = args.int_args[1];
    const int expire = args.int_args[2];
    if (target < 0 || target > 1 || ctx->roundCount >= expire) {
        return EffectResult::kOk;
    }
    ctx->heal_mod_pct[target] = -pct;
    return EffectResult::kOk;
}

EffectResult effect_2419_healmod_clear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    const int expire = args.int_args[2];
    if (target < 0 || target > 1 || ctx->roundCount + 1 < expire) {
        return EffectResult::kOk;    
    }
    ctx->heal_mod_pct[target] = 0;
    return EffectResult::kOk;
}

EffectResult effect_2419_dispel_both_yanshou(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    int total = 0, non_burn = 0, burn_rounds = 0;
    for (int side : {owner, target}) {
        std::array<int, kOfficialAbnormalStatusMaxId + 1> before{};
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (has_real_status(ctx, side, id))
                before[id] = ctx->abnormal_status_end_round[side][id] - ctx->roundCount;
        }
        g_core->dispel_active_anomalies(ctx, side);
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (before[id] <= 0 || has_real_status(ctx, side, id)) continue;
            ++total;
            if (id == kBurnId) burn_rounds += before[id];
            else ++non_burn;
        }
    }
    if (non_burn > 0) {
        const int pct = 100 * non_burn / total;
        const int start = ctx->round_effect_start_round(owner, 2, EffectWindowKind::InRounds);
        const int expire = start + 2;
        const std::vector<int> tick_args{target, pct, expire};
        if (start == ctx->roundCount) ctx->heal_mod_pct[target] = -pct;
        register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 2419, 2, tick_args,
                              &effect_2419_healmod_tick);
        register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, owner, 241902, 2, tick_args,
                              &effect_2419_healmod_clear);
    }
    if (burn_rounds > 0) yanshou_gain_shenju(ctx->getPet(owner), burn_rounds);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_572_burn_to_incinerate(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int src_status = args.int_args[2];
    const int chance = args.int_args[3];
    const int dst_status = args.int_args[4];
     
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !roll_skill_percent(*ctx, 572, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    const bool condition_met = (src_status == kBurnId)
        ? is_burn_all(ctx, target)
        : has_real_status(ctx, target, src_status);
    if (!condition_met) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, target, dst_status, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1820_low_damage_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    const DamageSnapshot& d = ctx->resolvedDamage;
    if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final >= threshold) {
        return EffectResult::kOk;
    }
    g_core->deal_true_damage(ctx, target, amount, owner);
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_2_low_hp_power_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(target);
    if (foe.hp * 2 >= pet_max_hp_of(foe)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[self];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_53_damage_multiplier(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int mult = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || mult <= 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{self, 1 - self, (mult - 1) * 100};
    const int start = register_round_effect(ctx, State::BATTLE_ROUND_START, self, 53,
                                            rounds, tick_args, &effect_set_damage_amp_extra);
    if (start == ctx->roundCount) {
        effect_set_damage_amp_extra(ctx, EffectArgs(tick_args));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1268_apply(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[1];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> pool{kBurnId, static_cast<int>(AbnormalStatusId::Frostbite),
                               static_cast<int>(AbnormalStatusId::Poison)};
     
    g_core->attach_random_anomalies(ctx, 1 - owner, pool, count,  100, owner,
                                    ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult effect_1268_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
     
    limited_skill::watch(ctx, owner, 1268, EventType::EVENT_OPPONENT_DEFEATED, WatcherScope::ON_STAGE, 1,
        [owner, count](BattleContext* battle, const BattleEvent& event) {
            if (event.actor != owner || event.target != 1 - owner) return false;
            register_next_rounds_effect(battle, State::BATTLE_ROUND_START, owner, 1268, 1,
                                        {owner, count}, &effect_1268_apply);
            return true;
        });
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(136, effect_136_miss_heal);
SKILL_EFFECT(533, effect_533_clear_both_stats);
SKILL_EFFECT(164, effect_164_take_hit_status);
SKILL_EFFECT(986, effect_986_first_amp_extra);
SKILL_EFFECT(1187, effect_1187_status_or_break);
SKILL_EFFECT(837, effect_837_growing_drain);
SKILL_EFFECT(2059, effect_2059_immune_then_drain);
SKILL_EFFECT(786, effect_786_random_anomaly);
SKILL_EFFECT(993, effect_993_all_stats_burn_double);
SKILL_EFFECT(881, effect_881_weak_priority);
SKILL_EFFECT(733, effect_733_reversal_then_status);
SKILL_EFFECT(1604, effect_1604_restore_pp);

SKILL_EFFECT(636, effect_636_clear_boost_then_status);
SKILL_EFFECT(1148, effect_1148_random_drain);
SKILL_EFFECT(108, effect_108_hit_by_attack_burn);
SKILL_EFFECT(96, effect_96_burn_power_double);
SKILL_EFFECT(663, effect_663_window);
SKILL_EFFECT(800, effect_800_window);
SKILL_EFFECT(1168, effect_1168_all_stats_anomaly_double);
SKILL_EFFECT(615, effect_615_window);
SKILL_EFFECT(1032, effect_1032_break_then_seal_attack);
SKILL_EFFECT(1845, effect_1845_loss_fixed);
SKILL_EFFECT(1853, effect_1853_hood_with_burst);
SKILL_EFFECT(1355, effect_1355_crit_immune);
SKILL_EFFECT(2054, effect_2054_window);
SKILL_EFFECT(1115, effect_1115_clear_drops_then_seal);
SKILL_EFFECT(1378, effect_1378_all_stats_chance_double);
SKILL_EFFECT(619, effect_619_opp_priority_down);

SKILL_EFFECT(1606, effect_1606_reversal_drain);
SKILL_EFFECT(1061, effect_1061_boost_reversal);
SKILL_EFFECT(2240, effect_2240_dispel_amp);
SKILL_EFFECT(2418, effect_2418_invalid_shield_hood);
SKILL_EFFECT(1605, effect_1605_chance_status);
SKILL_EFFECT(783, effect_783_boost_lost_pink);
SKILL_EFFECT(1676, effect_1676_window);
SKILL_EFFECT(1674, effect_1674_window);
SKILL_EFFECT(2199, effect_2199_hood_status);
SKILL_EFFECT(909, effect_909_first_status_or_fixed);
SKILL_EFFECT(919, effect_919_second_seal_attribute);
SKILL_EFFECT(2105, effect_2105_vanish_first_dead);
SKILL_EFFECT(1959, effect_1959_break_burn_or_double);
SKILL_EFFECT(2419, effect_2419_dispel_both_yanshou);
SKILL_EFFECT(572, effect_572_burn_to_incinerate);
SKILL_EFFECT(1820, effect_1820_low_damage_true);

 
SKILL_EFFECT(2, effect_2_low_hp_power_double);        
SKILL_EFFECT(53, effect_53_damage_multiplier);        
SKILL_EFFECT(1268, effect_1268_window);               
