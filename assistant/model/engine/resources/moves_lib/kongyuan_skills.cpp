 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "use_window.h"
#include "../absorb.h"
#include "ade_d43d5761_carrier.h"
#include "official_levels.h"
#include "limited_skill.h"
#include "counted_damage.h"
#include "../kongyuan_runtime.h"

namespace {

constexpr int kKongYuanMarkId = 2175;

 

 
 
bool damage_guard_suppressed(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return true;
    }
    constexpr int kBits = (1 << static_cast<int>(DamageEffectCategory::BLOCK))
                        | (1 << static_cast<int>(DamageEffectCategory::DETECT));
    return (ctx->getPet(owner).damage_suppress_mask & kBits) != 0;
}

 
 
 
 
void register_permanent_skill_node(BattleContext* ctx, State state, int owner, int id,
                                   std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || !fn) {
        return;
    }
    Effect e(id, 0, owner,  -1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, state, owner,  -1,
                                                 ctx->roundCount);
    ce->source_id_ = id;
    ctx->register_skill_effect(state, owner, std::move(ce));
}

 
 
 
 
 
 
constexpr int kPriorityWindowTailSource = 1 << 30;

void register_priority_window(BattleContext* ctx, int owner, int id, int rounds,
                              std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !fn) {
        return;
    }
    Effect e(id, 0, owner, rounds, EffectArgs(std::move(ints)), fn);
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner, rounds,
                                                 start);
    ce->source_id_ = kPriorityWindowTailSource;
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
}

 

 
 
 
int kongyuan_priority_level(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return 0;
    }
    return std::max(0, ctx->ws.preemptive_level[owner]);
}

 
int kongyuan_poems(BattleContext* ctx, int owner) {
    return kongyuan::kongyuan_pub_poems(ctx->plugin_storage, owner);
}

}   

 
 
 

namespace {

 
 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2092_gaoming_shitu(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int add_each = args.int_args[2];
    const int add_extra = args.int_args[3];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const bool had_poems = kongyuan_poems(ctx, owner) > 0;

    const int delta = had_poems ? add_each * 2 : add_each;    
    all_stats_up(ctx, owner, delta);

     
     
    kongyuan::kongyuan_cmd_poems_target(ctx->plugin_storage, owner,
                                       kongyuan_priority_level(ctx, owner));
     
    if (!had_poems) {
        kongyuan::kongyuan_cmd_poems_add(ctx->plugin_storage, owner, add_extra);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2093_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2] > 0 ? args.int_args[2] : 3;
    const int low_denom = args.int_args[3] > 0 ? args.int_args[3] : 2;
    const int seal_rounds = args.int_args[4] > 0 ? args.int_args[4] : 2;
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    int amount = max_hp_of(ctx, opp) / denom;
    if (ctx->getPet(owner).hp * low_denom < max_hp_of(ctx, owner)) {
        amount *= 2;    
    }
    if (absorb_hp::take(ctx, owner, opp, amount, DamageKind::PERCENT_VALUE).lost > 0) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(opp, ImmunityType::HEAL_BLOCK, coverage_all(),  0,
                         seal_rounds,  2093,
                         false, EffectScope::ON_STAGE,
                         0,  2093);
    return EffectResult::kOk;
}

EffectResult effect_2093_gaoming_drain_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 7) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    register_window_from_now(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 2093, rounds,
                          {owner, 1 - owner, args.int_args[3], args.int_args[4], args.int_args[5]},
                          &effect_2093_tick);
    register_window_from_now(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 2093, rounds,
                          {owner, 1 - owner, args.int_args[3], args.int_args[4], args.int_args[5]},
                          &effect_2093_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_2094_poem_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int per_pct = args.int_args[2];
    const int threshold = args.int_args[3];
    const int per_true = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int poems = kongyuan_poems(ctx, owner);
    if (poems <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(per_pct * poems);
    if (poems > threshold && per_true > 0 && g_core && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, opp, per_true * poems, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2095_tick_down_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[0];
    const int down = args.int_args[2];
    if (opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[opp] -= down;
    return EffectResult::kOk;
}

EffectResult effect_2095_full_hp_fear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int rounds = args.int_args[4];
    const int down = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(owner).hp < max_hp_of(ctx, owner)) return EffectResult::kOk;
    bool landed = false;
    if (roll_skill_percent(*ctx, 2095, 0, owner, opp, chance)) {
        landed = anomaly_triggered(
            g_core->apply_anomaly(ctx, opp, status, random_anomaly_duration(), owner));
    }
    if (!landed && rounds > 0 && down > 0) {
        register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 2095, rounds,
                                    {opp, 0, down}, &effect_2095_tick_down_priority);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2097_low_hp_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp >= max_hp_of(ctx, owner)) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx, owner, opp,  2097,
                        true,  false,
                        0,  rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2098_tick_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
     
    const int owner = args.int_args[0];
    const int bonus = args.int_args[2];
    const int threshold = args.int_args[3];
    const int bonus_high = args.int_args[4];
    if (owner < 0 || owner > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    const int level = kongyuan_priority_level(ctx, owner);
    ctx->ws.preemptive_level[owner] += (level > threshold) ? bonus_high : bonus;
    return EffectResult::kOk;
}

EffectResult effect_2098_priority_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
    register_priority_window(ctx, owner, 2098, rounds,
                             {owner, 0, args.int_args[3], args.int_args[4], args.int_args[5]},
                             &effect_2098_tick_priority);
    return EffectResult::kOk;
}

}   

 
 
 

namespace {

 
 
 
 
 
EffectResult effect_1925_drain_max_hp_fraction(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    (void)absorb_hp::take(ctx, owner, opp, max_hp_of(ctx, opp) / denom, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

 
EffectResult effect_436_pink_own_lost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int lost = max_hp_of(ctx, owner) - ctx->getPet(owner).hp;
    if (lost <= 0) {
        return EffectResult::kOk;
    }
     
    g_core->deal_pink_damage(ctx, opp, lost * pct / 100, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_514_pink_opp_lost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner,
        ctx->roundCount, 1, true, [owner, opp, pct](BattleContext* c, const BattleEvent& e) {
            if (e.actor != owner || e.target != opp || c->getPet(opp).hp <= 0) return;
            const int lost = max_hp_of(c, opp) - c->getPet(opp).hp;
            if (lost > 0)
                g_core->deal_pink_damage(c, opp, lost * pct / 100, DamageKind::PERCENT_VALUE, owner);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 514);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_751_pink_opp_current(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int value = ctx->getPet(opp).hp * pct / 100;
    if (value <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, opp, value, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1808_round_effect_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const bool had_round = ctx->has_round_effects(opp)
        || ctx->rule_center_.has_round_type(opp);
    if (!had_round) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->break_round_effects) {
        g_core->break_round_effects(ctx, opp);
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_872_drain_boost_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0
        || !g_core->transfer_stat_boosts || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx, owner, opp,  872,
                        true,  false,
                        0,  rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1701_chance_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance_arg = args.int_args[2];
    if (owner < 0 || owner > 1 || chance_arg <= 0) {
        return EffectResult::kOk;
    }
    int chance = chance_arg;
    if (ctx->is_second_mover(owner)) {
        chance *= 2;    
    }
    if (!roll_skill_percent(*ctx, 1701, 0, owner, args.int_args[1], chance)) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_818_reflect_taken(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const DamageSnapshot& d = ctx->resolvedDamage;
    if (d.defenderId != owner || d.attackerId < 0 || d.attackerId > 1
        || !d.isRed || d.final <= 0) {
        return EffectResult::kOk;    
    }
    if (damage_guard_suppressed(ctx, owner)) {
        return EffectResult::kOk;    
    }
     
    auto& attacker=ctx->getPet(d.attackerId);
    attacker.hp=std::max(0,attacker.hp-d.final);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1652_power_by_lost_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int step_pct = args.int_args[2];
    const int per_step = args.int_args[3];
    if (owner < 0 || owner > 1 || step_pct <= 0 || per_step <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, owner);
    const int lost = max_hp - ctx->getPet(owner).hp;
    if (lost <= 0) {
        return EffectResult::kOk;
    }
    const int steps = lost * 100 / (max_hp * step_pct);
    if (steps <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.skill_power_view[owner] += steps * per_step;
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1218_not_defeated_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1218, rounds,
                                {owner, 0, bonus}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
EffectResult effect_448_roundly_stats(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta == 0) {
            continue;
        }
        if (delta < 0) {
            if (g_core->stat_drop) {
                g_core->stat_drop(ctx, opp, official_levels::slot[i], -delta, owner);
            }
        } else if (g_core->stat_change) {
            g_core->stat_change(ctx, opp, official_levels::slot[i], delta);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_448_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 9) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    std::vector<int> tick{owner, 1 - owner};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        tick.push_back(args.int_args[3 + i]);
    }
     
     
    if (ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute)) {
        effect_448_roundly_stats(ctx, EffectArgs(tick));
    } else {
        ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner,
            ctx->roundCount, 1, true, [owner, tick](BattleContext* c, const BattleEvent& e) {
                if (e.actor == owner) effect_448_roundly_stats(c, EffectArgs(tick));
            }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 448);
    }
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 448,
                                    rounds - 1, tick, &effect_448_roundly_stats);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1162_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[1];
    const int status = args.int_args[2];
    const int times = args.int_args[3];
    const int points = args.int_args[4];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (roll_skill_percent(*ctx, 1162, 0, owner, 1 - owner, chance)) {
        landed = anomaly_triggered(
            g_core->apply_anomaly(ctx, 1 - owner, status, random_anomaly_duration(), owner));
    }
    if (landed || times <= 0 || points <= 0) {
        return EffectResult::kOk;
    }
    counted_damage::reduce<1162>(ctx, owner, times, points);
    return EffectResult::kOk;
}

EffectResult effect_1162_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    const std::vector<int> tick{owner, args.int_args[3], args.int_args[4],
                                args.int_args[6], args.int_args[7]};
    register_window_from_now(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1162, rounds, tick,
                          &effect_1162_tick);
    register_window_from_now(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1162, rounds, tick,
                          &effect_1162_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1035_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[1];
    const int status = args.int_args[2];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 1035, 1, owner, 1 - owner, chance)) {
        g_core->apply_anomaly(ctx, 1 - owner, status, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_1035_hit_fear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 7 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int rounds = args.int_args[4];
    const int fallback_chance = args.int_args[5];
    const int fallback_status = args.int_args[6];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (roll_skill_percent(*ctx, 1035, 0, owner, 1 - owner, chance)) {
        landed = anomaly_triggered(
            g_core->apply_anomaly(ctx, 1 - owner, status, random_anomaly_duration(), owner));
    }
    if (landed || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick{owner, fallback_chance, fallback_status};
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1035, rounds, tick,
                                &effect_1035_tick);
    register_next_rounds_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1035, rounds, tick,
                                &effect_1035_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1165_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || seal_rounds <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::monitor_foe(ctx, owner, 1165, rounds,
        [owner, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - owner || ev.target != owner || ev.used_attribute) return;
            foe_bound::seal(c, owner, 1165, SealKind::SEAL_ATTRIBUTE_HIT, seal_rounds, true, c->roundCount + 1);
        });
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_2099_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->heal_amount
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];        
    const int denom = args.int_args[1] > 0 ? args.int_args[1] : 3;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
     
    if (!executed_skill_this_round(ctx, opp) || executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(owner).hp;
    g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) / denom);
    const int healed = ctx->getPet(owner).hp - before;
    if (healed > 0) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_2099_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    const int start = ctx->round_effect_start_round(owner, rounds);
    const int epoch = ctx->round_effect_valid_id[owner];
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 2099, rounds, {owner},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    for (auto state : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2099, 0, owner, rounds, EffectArgs(std::vector<int>{owner, denom, start, epoch}),
            [](BattleContext* c, const EffectArgs& a) {
                if (c->roundCount < a.int_args[2] || c->round_effect_valid_id[a.int_args[0]] != a.int_args[3])
                    return EffectResult::kOk;
                return effect_2099_tick(c, a);
            });
        auto tick = std::make_unique<ContinuousEffect>(e, state, 1-owner, rounds, start);
        tick->scope_ = EffectScope::TEAM;
        tick->source_id_ = 2099;
        ctx->register_skill_effect(state, 1-owner, std::move(tick));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_886_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int pct = kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886000 + owner);
    if (pct > 0) {
        ctx->ws.defense_ignore_pct[1 - owner] = pct;
    }
    return EffectResult::kOk;
}

EffectResult effect_886_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    int& pct = kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886000 + owner);
     
    const int armed = kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886100 + owner);
    if (pct <= 0 || ctx->skill_use_seq[owner] <= armed) {
        return EffectResult::kOk;
    }
    if (executed_skill_this_round(ctx, owner) && executed_skill_is_attack(ctx, owner)) {
        pct = 0;    
        ctx->ws.defense_ignore_pct[1 - owner] = 0;
    }
    return EffectResult::kOk;
}

EffectResult effect_886_next_attack_ignore_def(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886000 + owner) = pct;
    kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886100 + owner) = ctx->skill_use_seq[owner];
    if (kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886900 + owner)) {
        return EffectResult::kOk;    
    }
    kongyuan::kongyuan_slot(ctx->getPet(owner).on_stage_storage, 886900 + owner) = 1;
    const std::vector<int> self{owner};
    register_permanent_skill_node(ctx, State::BATTLE_ROUND_START, owner, 886, self,
                                  &effect_886_round_start);
    register_permanent_skill_node(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 886, self,
                                  &effect_886_after_action);
    register_permanent_skill_node(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 886, self,
                                  &effect_886_after_action);
     
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1775_pp_zero_next(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int times = args.int_args[2];
    if (owner < 0 || owner > 1 || times <= 0) {
        return EffectResult::kOk;
    }
    kongyuan::kongyuan_slot(ctx->plugin_storage, 1775000 + owner) = times;
    if (kongyuan::kongyuan_slot(ctx->plugin_storage, 1775900 + owner)) {
        return EffectResult::kOk;    
    }
    kongyuan::kongyuan_slot(ctx->plugin_storage, 1775900 + owner) = 1;
    auto on_use = [owner](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.actor != 1 - owner) {
            return;
        }
        int& pending = kongyuan::kongyuan_slot(c->plugin_storage, 1775000 + owner);
        if (pending <= 0) {
            return;
        }
        const int opp = 1 - owner;
        constexpr int kActionSelectSkill = 1;
        if (c->roundChoice[opp][0] != kActionSelectSkill) {
            return;
        }
        const int slot = c->roundChoice[opp][1];
        auto& skills = c->seerRobot[opp].elfPets[c->on_stage[opp]].skills;
        if (slot < 0 || slot >= static_cast<int>(skills.size())) {
            return;
        }
        --pending;
        if (skills[static_cast<std::size_t>(slot)].pp > 0) {
            (void)g_core->pp_zero_slot(c, opp, slot, owner);
        }
    };
    for (const EventType type : {EventType::EVENT_HIT, EventType::EVENT_SKILL_INVALID}) {
        ctx->event_center_.register_watcher(type, owner, ctx->roundCount,
                                            0,  false, on_use,
                                           WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

}   

 
 
 
 
 
 
 
SKILL_EFFECT(1925, effect_1925_drain_max_hp_fraction);
SKILL_EFFECT(436, effect_436_pink_own_lost);
SKILL_EFFECT(514, effect_514_pink_opp_lost);
SKILL_EFFECT(751, effect_751_pink_opp_current);
SKILL_EFFECT(872, effect_872_drain_boost_seal);
SKILL_EFFECT(886, effect_886_next_attack_ignore_def);
SKILL_EFFECT(1035, effect_1035_hit_fear);
SKILL_EFFECT(1162, effect_1162_window);
SKILL_EFFECT(1165, effect_1165_window);
 
 
SKILL_EFFECT(1218, effect_1218_not_defeated_priority);
SKILL_EFFECT(1701, effect_1701_chance_double);
SKILL_EFFECT(1775, effect_1775_pp_zero_next);
SKILL_EFFECT(1808, effect_1808_round_effect_damage_up);
SKILL_EFFECT(818, effect_818_reflect_taken);
SKILL_EFFECT(1652, effect_1652_power_by_lost_hp);
SKILL_EFFECT(448, effect_448_window);
SKILL_EFFECT(2092, effect_2092_gaoming_shitu);
SKILL_EFFECT(2093, effect_2093_gaoming_drain_window);
SKILL_EFFECT(2094, effect_2094_poem_damage);
SKILL_EFFECT(2095, effect_2095_full_hp_fear);
SKILL_EFFECT(2097, effect_2097_low_hp_seal);
SKILL_EFFECT(2098, effect_2098_priority_window);
SKILL_EFFECT(2099, effect_2099_window);

namespace { constexpr int kCharges1162 = counted_damage::key(1162); }
STATE_DISPLAY_FN(kCharges1162, "烬灭书章减伤剩余次数", counted_damage::display)
