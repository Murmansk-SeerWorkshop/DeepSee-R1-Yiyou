#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "limited_skill.h"
#include "../monika_runtime.h"

namespace {

constexpr int kMark = 2492;

 
EffectResult effect_2425_amp_by_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int base = args.int_args[2];
    const int per = args.int_args[3];
    const int threshold = args.int_args[4];
    const int bonus = args.int_args[5];
    auto low = [&](int side) {
        int n = 0;
        for (const Skills& s : ctx->getPet(side).skills) {
            if (s.id > 0 && s.pp != -1 && s.pp <= threshold) {
                ++n;
            }
        }
        return n;
    };
    if (per <= 0) return EffectResult::kOk;
    const int stacks = (low(owner) + low(1 - owner)) / per;
    amp_extra(ctx, owner, base + bonus * stacks);
    return EffectResult::kOk;
}

 
int remaining_law_after_cost(int lv) {
    return lv == 5 ? lv : lv - lv / 2;
}

 
EffectResult effect_2426_kill_lv(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
     
     
    const int slot = ctx->on_stage[target];
    const int round = ctx->roundCount;
    const int from = ctx->on_stage[owner];
    limited_skill::watch(ctx, owner, 2426, EventType::EVENT_OPPONENT_DEFEATED,
        WatcherScope::ON_STAGE, 1,
        [=](BattleContext* b, const BattleEvent& ev) {
            if (b->roundCount != round || ev.actor != owner || ev.target != target ||
                ev.slot != slot || b->on_stage[owner] != from || b->getPet(owner).hp <= 0 ||
                b->seerRobot[target].elfPets[slot].hp > 0) return false;
            const int remaining = remaining_law_after_cost(
                moni_pub_get(b->plugin_storage, kMoniPubLv + owner));
            moni_set_law(b, owner, remaining);
            if (remaining > 0) {
                 
                 
                const int start = b->round_effect_start_round(owner, remaining, EffectWindowKind::NextRounds);
                b->rule_center_.grant_attack_nullify(target, 2426, target, remaining, start,
                                                     EffectScope::TEAM);
                b->rule_center_.grant_attach_ban(target, 2426, target, RuleCenter::kAttachBanAnomaly,
                                                coverage_all(), remaining, start, EffectScope::TEAM);
            }
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_2427_lv_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core
        || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
     
    const int lv = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
    const int remaining = remaining_law_after_cost(lv);
    moni_set_law(ctx, owner, remaining);
    if (remaining > 0) {
        ctx->grant_skill_invalid(owner, target, ctx->on_stage[owner], 2427,
                                 SealKind::SEAL_ATTRIBUTE_HIT, 0, remaining, false);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2428_sync_lv(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int lv = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
    const int bi = moni_pub_get(ctx->plugin_storage, kMoniPubBi + owner);
    if (lv < bi) {
        moni_set_law(ctx, owner, lv + bi);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2429_pp_zero_cond(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slots_n = args.int_args[2];
    if (!ctx->has_round_effects(target)) {
        return EffectResult::kOk;
    }
    int idx[5] = {0, 1, 2, 3, 4};
    for (int i = 4; i > 0; --i) {
        const int j = choose_skill_range(*ctx, 2429, 0, owner, target, 0, i);
        std::swap(idx[i], idx[j]);
    }
    for (int i = 0; i < slots_n && i < 5; ++i) {
        g_core->pp_zero_slot(ctx, target, idx[i],  owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2430_no_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
     
    if (ctx->ws.round_taken_attack_damage[target] > 0 ||
        ctx->ws.shield_damage_absorbed[target][ctx->on_stage[target]] > 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects) {
        g_core->break_round_effects(ctx, target);
    }
    if (is_valid_abnormal_status_id(anomaly) && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2432_pp_inherit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->pp_restore_points) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int per = args.int_args[2];
    const int points = args.int_args[3];
    if (owner < 0 || owner > 1 || per <= 0 || points <= 0 || ctx->ws.raw_attack_damage[owner] <= 0) {
        return EffectResult::kOk;
    }
    auto& store = ctx->getPet(owner).soulmark_storage;
    const int key = 2432000 + owner;
    const int hits = 1 + (store.count(key) ? any_int_or(store[key]) : 0);
    store[key] = hits % per;
    if (hits < per) return EffectResult::kOk;
    const int bank = 2432100 + owner;
    const int total = points + (store.count(bank) ? any_int_or(store[bank]) : 0);
    store[bank] = total;
    const int from = ctx->on_stage[owner];
    limited_skill::watch(ctx, owner, 2432, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner, from, bank, total](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner) return false;
            c->seerRobot[owner].elfPets[from].soulmark_storage.erase(bank);
            for (int i = 0; i < total; ++i) {
                int slots[5], n = 0;
                for (int j = 0; j < 5; ++j) {
                    const auto& sk = c->getPet(owner).skills[j];
                    if (sk.pp >= 0 && sk.pp < sk.maxPP) slots[n++] = j;
                }
                if (n == 0) break;
                const int pick = choose_skill_range(*c, 2432, 0, owner, owner, 0, n-1,
                                                    ChanceSingleton::SkipDraw);
                g_core->pp_restore_points(c, owner, slots[pick], 1);
            }
            return true;
        });
    return EffectResult::kOk;
}

 
 
 
 
 
constexpr int kNzCap = 4;    

inline void monika_gain_nz(BattleContext* ctx, int owner, int n) {
    const int nz = moni_pub_get(ctx->plugin_storage, kMoniPubNz + owner);
    moni_pub_set(ctx->plugin_storage, kMoniPubNz + owner,
                 nz + n > kNzCap ? kNzCap : nz + n);
}

 
 
EffectResult effect_710_clear_drops_then_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                         0, rounds,  0,  false,
                        EffectScope::ON_STAGE,  0,  710);
    return EffectResult::kOk;
}

 
 
EffectResult effect_720_dodge_if_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || ctx->is_second_mover(owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[owner] = 1.0f;
    return EffectResult::kOk;
}

 
 
EffectResult effect_736_clear_boost_then_seal_attr(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts
        || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx,  owner,  target,  736,
                        true,  false,
                        0,  rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
EffectResult effect_738_attr_watch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int watch_rounds = args.int_args[2];
    const int null_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || watch_rounds <= 0 || null_rounds <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::monitor_foe(ctx, owner, 738, watch_rounds,
        [owner, null_rounds](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor != 1 - owner || !ev.used_attribute) return;
             
            c->rule_center_.grant_attack_nullify(ev.actor, 738, ev.actor, null_rounds,
                c->roundCount + 1, EffectScope::ON_STAGE, c->round_effect_valid_id[ev.actor]);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_879_break_then_full_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->break_round_effects || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, self, max_hp_of(ctx, self));
    return EffectResult::kOk;
}

 
EffectResult effect_939_second_mover_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0
        || !acted_second(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int value = max_hp_of(ctx, owner) / denom;
    if (value <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, value, DamageKind::PERCENT_VALUE, owner);
    g_core->heal_amount(ctx, owner, value);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1054_reverse_drops_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_reversal
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1382_lv_on_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int gain = args.int_args[2];
    const int threshold = args.int_args[3];
    const int extra = args.int_args[4];
    if (owner < 0 || owner > 1 || gain <= 0) {
        return EffectResult::kOk;
    }
    int n = gain;
    if (extra > 0 && ctx->resolvedDamage.final > threshold) {
        n += extra;
    }
    monika_gain_nz(ctx, owner, n);
    return EffectResult::kOk;
}

 
EffectResult effect_1383_all_up_maybe_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || delta <= 0) {
        return EffectResult::kOk;
    }
    const int mult =
        moni_pub_get(ctx->plugin_storage, kMoniPubNz + owner) > 0 ? 2 : 1;
    all_stats_up(ctx, owner, delta * mult);
    return EffectResult::kOk;
}

 
EffectResult effect_1384_gain_lv(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int gain = args.int_args[2];
    if (owner < 0 || owner > 1 || gain <= 0) {
        return EffectResult::kOk;
    }
    monika_gain_nz(ctx, owner, gain);
    return EffectResult::kOk;
}

 
EffectResult effect_1385_consume_all_lv_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int nz = moni_pub_get(ctx->plugin_storage, kMoniPubNz + owner);
    moni_pub_set(ctx->plugin_storage, kMoniPubNz + owner, 0);
    int idx[5] = {0, 1, 2, 3, 4};
    for (int i = 4; i > 0; --i) {
        const int j = choose_skill_range(*ctx, 1385, 0, owner, target, 0, i);
        std::swap(idx[i], idx[j]);
    }
    for (int i = 0; i < nz && i < 5; ++i) {
        g_core->pp_zero_slot(ctx, target, idx[i],  owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1485_conditional_anomaly_pair(BattleContext* ctx, const EffectArgs& args) {
    const int* p = args.int_args;
    if (!ctx || !p || args.int_count < 6 || !g_core || !g_core->apply_anomaly_checked)
        return EffectResult::kOk;
    const int owner = p[0], target = p[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || ctx->getPet(target).hp <= 0)
        return EffectResult::kOk;
    bool boosted = false;
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat)
        if (ctx->ability_level(target, stat) > 0) boosted = true;
    auto apply = [&](int probability, int id) {
        return anomaly_triggered(g_core->apply_anomaly_checked(ctx, target, id, random_anomaly_duration(),
                                                               owner, probability, ChanceSource::Skill));
    };
    if (boosted && !apply(p[2], p[3])) apply(p[4], p[5]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1558_crit_amp_tick(BattleContext* ctx, const EffectArgs& args) {
    const int owner = args.int_args[0];
    if (ctx->crit_happened[owner] && ctx->roundCount >= args.int_args[2])
        ctx->ws.damage_add_pct[owner] += args.int_args[1];
    return EffectResult::kOk;
}

EffectResult effect_1558_crit_amp_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || bonus <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT})
        register_next_rounds_effect(ctx, st, owner, 1558, rounds,
                                    {owner, bonus, ctx->roundCount+1}, &effect_1558_crit_amp_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1909_retrigger_tick(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_1909_retrigger_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->reset_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    if (owner >= 0 && owner <= 1 && ctx->roundCount == args.int_args[2] && ctx->getPet(owner).hp > 0)
        g_core->reset_hp(ctx, owner, pct);
    return EffectResult::kOk;
}

EffectResult effect_1909_reset_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->reset_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    const int threshold_pct = args.int_args[3];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
     
    const bool again = 100LL * ctx->getPet(owner).hp > 1LL * max_hp_of(ctx, owner) * threshold_pct;
    g_core->reset_hp(ctx, owner, pct);
    if (again) {
        constexpr auto at = State::BATTLE_OLD_ROUND_END_2;
        Effect e(1909, 0, owner, -1, EffectArgs(std::vector<int>{owner, pct, ctx->roundCount}),
                 &effect_1909_retrigger_tick);
        auto next = std::make_unique<ContinuousEffect>(e, at, owner, -1, ctx->roundCount);
        next->source_id_ = 1909;
        next->once_ = true;
        ctx->register_skill_effect(at, owner, std::move(next));
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2380_arm_crit_execute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int charges = args.int_args[2];
    if (owner < 0 || owner > 1 || charges <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[990238000 + owner] = charges;
     
    limited_skill::watch(ctx, owner, 2380, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner) return false;
            c->plugin_storage.erase(990238000 + owner);
            return true;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2425, effect_2425_amp_by_pp);
SKILL_EFFECT(2426, effect_2426_kill_lv);
SKILL_EFFECT(2427, effect_2427_lv_seal);
SKILL_EFFECT(2428, effect_2428_sync_lv);
SKILL_EFFECT(2429, effect_2429_pp_zero_cond);
SKILL_EFFECT(2430, effect_2430_no_damage);
SKILL_EFFECT(2432, effect_2432_pp_inherit);
 
SKILL_EFFECT(710, effect_710_clear_drops_then_immune);
SKILL_EFFECT(720, effect_720_dodge_if_first);
SKILL_EFFECT(736, effect_736_clear_boost_then_seal_attr);
SKILL_EFFECT(738, effect_738_attr_watch);
SKILL_EFFECT(879, effect_879_break_then_full_heal);
SKILL_EFFECT(939, effect_939_second_mover_drain);
SKILL_EFFECT(1054, effect_1054_reverse_drops_then_anomaly);
SKILL_EFFECT(1382, effect_1382_lv_on_damage);
SKILL_EFFECT(1383, effect_1383_all_up_maybe_double);
SKILL_EFFECT(1384, effect_1384_gain_lv);
SKILL_EFFECT(1385, effect_1385_consume_all_lv_pp_zero);
SKILL_EFFECT(1485, effect_1485_conditional_anomaly_pair);
SKILL_EFFECT(1558, effect_1558_crit_amp_window);
SKILL_EFFECT(1909, effect_1909_reset_hp);
SKILL_EFFECT(2380, effect_2380_arm_crit_execute);
