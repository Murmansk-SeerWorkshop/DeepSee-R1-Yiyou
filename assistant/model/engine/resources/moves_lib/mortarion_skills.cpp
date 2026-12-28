#include "use_window.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "ade_d43d5761_carrier.h"
#include "limited_skill.h"
#include "ratio_absorb.h"

namespace {

 
 
 

 
 
 
EffectResult effect_531_low_damage_fear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    constexpr int kThreshold = 280;
    const int dealt = ctx->resolvedDamage.final;
    if (dealt >= kThreshold) {
        return EffectResult::kOk;    
    }
    int chance = (kThreshold - dealt) / 2;
    if (chance > 100) {
        chance = 100;
    }
    if (!roll_skill_percent(*ctx, 531, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, target, static_cast<int>(AbnormalStatusId::Fear),
                          random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
EffectResult effect_942_break_and_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2] > 0 ? args.int_args[2] : 3;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->break_round_effects || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, target) == BreakResult::SUCCESS) {
        g_core->drain_hp(ctx, owner, target, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1478_switch_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
     
     
     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    ctx->rule_center_.grant_switch_lock(owner,  1478, target, rounds, start,
                                        EffectScope::ON_STAGE,
                                         ctx->round_effect_valid_id[target]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_951_boost_reversal_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_boost_reversal
        || g_core->stat_boost_reversal(ctx, target) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  45951,  false,
                        EffectScope::TEAM,  counts,  951);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1809_hood_break_fear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int pct = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).hood_bank_.add(ShieldBank::kSoulShieldPriority, amount,
                                      1809,  0);
    if (!is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    limited_skill::watch(ctx, owner, 1809, EventType::EVENT_SHIELD_BROKEN, WatcherScope::ON_STAGE, 0,
        [owner, pct, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || c->getPet(owner).hood_bank_.quantity_of(1809) > 0)
                return false;
            if (roll_skill_percent(*c, 1809, 0, owner, 1-owner, pct))
                g_core->apply_anomaly(c, 1-owner, anomaly, random_anomaly_duration(), owner);
            return true;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_793_low_damage_dot(BattleContext* ctx, const EffectArgs& args);
EffectResult effect_793_tick(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_793_low_damage_dot(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int rounds = args.int_args[3] > 0 ? args.int_args[3] : 1;
    const int amount = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
    Effect wrapper(793, 0, owner,  -1,
                   EffectArgs(std::vector<int>{owner, target, amount}), &effect_793_tick);
    auto ce = std::make_unique<ContinuousEffect>(
        wrapper, State::BATTLE_ROUND_START, owner, rounds, ctx->roundCount + 1);
    ce->source_id_ = 793;
    ce->scope_ = EffectScope::ON_STAGE;    
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    return EffectResult::kOk;
}

EffectResult effect_793_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION,
                     State::BATTLE_FIRST_EXTRA_ACTION, State::BATTLE_SECOND_EXTRA_ACTION}) {
        Effect e(793, 0, owner, 1, EffectArgs(std::vector<int>{owner, target, amount}),
                 [](BattleContext* b, const EffectArgs& a) {
                     const int s = a.int_args[0];
                     const bool skip = b->currentState == State::BATTLE_FIRST_EXTRA_ACTION ||
                                       b->currentState == State::BATTLE_SECOND_EXTRA_ACTION;
                     if (skip != b->ws.skill_used[s] && b->getPet(s).hp > 0)
                         g_core->deal_pink_damage(b, a.int_args[1], a.int_args[2], DamageKind::FIXED, s);
                     return EffectResult::kOk;
                 });
        auto tick = std::make_unique<ContinuousEffect>(e, st, owner, 1, ctx->roundCount);
        tick->source_id_ = 793;
        tick->once_ = true;
        ctx->passive_effects.register_effect(st, owner, std::move(tick), ctx->round_effect_valid_id[owner]);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1070_priority_vs_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(target, stat) < 0) {
            ctx->ws.preemptive_level[owner] += 1;
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_882_power_per_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int per = args.int_args[2];
    if (owner < 0 || owner > 1 || per <= 0) {
        return EffectResult::kOk;
    }
    int boosts = 0;
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(owner, stat) > 0) {
            ++boosts;
        }
    }
     
    ctx->ws.skill_power_view[owner] += per * boosts;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1209_clear_both_sides(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_seg = args.int_args[2] > 0 ? args.int_args[2] : 50;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->clear_stat_boosts || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
     
    auto stages = [ctx](int side) {
        int sum = 0;
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i)
            sum += std::abs(ctx->ability_level(side, i));
        return sum;
    };
    int segs = 0;
    for (int side : {target, owner}) {
        const int before = stages(side);
        g_core->clear_stat_boosts_as(ctx, side, owner);
        g_core->clear_stat_drops(ctx, side);
        segs += before - stages(side);
    }
    if (segs > 0 && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, segs * per_seg, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1613_no_boost_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    int amount = args.int_args[2];
    const int extra = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(owner, stat) > 0) {
            return EffectResult::kOk;    
        }
    }
    if (!ctx->is_second_mover(owner)) {
        amount += extra;    
    }
    g_core->drain_hp_amount(ctx, owner, target, amount);
    return EffectResult::kOk;
}

 
EffectResult effect_744_hp_advantage_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp > ctx->getPet(target).hp) {
        g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1910_boost_hood_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || delta <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hood_bank_.total() > 0) {
        delta *= 2;    
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {    
        g_core->stat_change(ctx, owner, stat, delta);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_922_feedback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < args.int_args[2]) return EffectResult::kOk;
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    std::vector<std::pair<int, int>> drops;    
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        const int lv = ctx->ability_level(owner, stat);
        if (lv < 0) {
            drops.emplace_back(stat, lv);
        }
    }
    for (const auto& [stat, lv] : drops) {
        g_core->stat_change(ctx, owner, stat, -lv);           
        g_core->stat_drop(ctx, target, stat, -lv, owner);     
    }
    return EffectResult::kOk;
}

EffectResult effect_922_feedback_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_2, owner, 922, rounds,
                          {owner, target, ctx->round_effect_start_round(owner, rounds)}, &effect_922_feedback_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_157_retaliate_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count >= 3 && args.int_args[2] > 0, 157, args, "缺反弱回合数");
    const int owner = args.int_args[0];
    limited_skill::during(ctx, owner, 157, EventType::EVENT_HIT, args.int_args[2],
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - owner || ev.target != owner || !executed_skill_is_attack(c, ev.actor))
                return;
             
            for (int stat : {2, 3, 5}) g_core->stat_drop(c, ev.actor, stat, 1, owner);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_717_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (ctx->roundCount < args.int_args[4]) return EffectResult::kOk;
    const int owner = args.int_args[0], target = args.int_args[1];
    if (!executed_skill_this_round(ctx, owner) || ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;
    }
    const bool low = 1LL * ctx->getPet(owner).hp * args.int_args[3] < max_hp_of(ctx, owner);
    ratio_absorb::apply(ctx, owner, target, args.int_args[2], 1, low ? 2 : 1);
    return EffectResult::kOk;
}

EffectResult effect_717_drain_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core ||
        !g_core->deal_pink_damage || !g_core->heal_amount) return EffectResult::kOk;
    const auto* a = args.int_args;
    if (a[0] < 0 || a[0] > 1 || a[1] != 1 - a[0] || a[3] <= 0 || a[4] <= 0)
        return EffectResult::kOk;
    const int slot = ctx->executing_skill_slot(a[0]);
    const int move = slot >= 0 ? ctx->getPet(a[0]).skills[slot].id : -1;
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, a[0], 717, a[2], {a[0], a[1], a[3], a[4],
                               ctx->roundCount, move},
                              &effect_717_drain_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_602_drop_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    g_core->stat_drop(ctx, target,  3  , 1, owner);
    g_core->stat_drop(ctx, target,  4  , 1, owner);
    return EffectResult::kOk;
}

EffectResult effect_602_attack_drop_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2] > 0 ? args.int_args[2] : 3;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    Effect wrapper(602, 0, owner,  -1,
                   EffectArgs(std::vector<int>{owner, target}), &effect_602_drop_tick);
    auto ce = std::make_unique<ContinuousEffect>(
        wrapper, State::BATTLE_ROUND_START, owner, rounds, ctx->round_effect_start_round(owner, rounds));
    ce->source_id_ = 602;
    ce->scope_ = EffectScope::ON_STAGE;
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    return EffectResult::kOk;
}

 
 
EffectResult effect_1077_punish_payload(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int penalty_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < args.int_args[4]) return EffectResult::kOk;
    if (!executed_skill_this_round(ctx, target) || !executed_skill_is_attack(ctx, target))
        return EffectResult::kOk;
     
    bool landed = false;
    if (g_core->apply_anomaly && is_valid_abnormal_status_id(anomaly)) {
        const ApplyAnomalyResult r = g_core->apply_anomaly(
            ctx, target, anomaly, random_anomaly_duration(), owner);
        landed = anomaly_triggered(r);
    }
    if (!landed) {
         
        foe_bound::seal(ctx, owner, 1077, SealKind::SEAL_ATTRIBUTE_HIT, penalty_rounds, false, ctx->roundCount + 1);
    }
    return EffectResult::kOk;
}

EffectResult effect_1077_attack_punish(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2], penalty = args.int_args[4];
    if (owner < 0 || owner > 1 || target != 1 - owner || rounds <= 0 || penalty <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(owner, rounds);
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1077, rounds,
                          {owner, target, args.int_args[3], penalty, start}, &effect_1077_punish_payload);
    return EffectResult::kOk;
}

}   

 
 
 

     
    SKILL_EFFECT(951, effect_951_boost_reversal_immunity);    
    SKILL_EFFECT(1809, effect_1809_hood_break_fear);          
    SKILL_EFFECT(1478, effect_1478_switch_lock);              
    SKILL_EFFECT(793, effect_793_low_damage_dot);             

     
    SKILL_EFFECT(942, effect_942_break_and_drain);            
    SKILL_EFFECT(531, effect_531_low_damage_fear);            

     
    SKILL_EFFECT(1070, effect_1070_priority_vs_drop);         
    SKILL_EFFECT(882, effect_882_power_per_boost);            
    SKILL_EFFECT(1209, effect_1209_clear_both_sides);         

     
    SKILL_EFFECT(1077, effect_1077_attack_punish);            
    SKILL_EFFECT(1613, effect_1613_no_boost_drain);           
    SKILL_EFFECT(744, effect_744_hp_advantage_fixed);         

     
    SKILL_EFFECT(922, effect_922_feedback_drops);             
    SKILL_EFFECT(157, effect_157_retaliate_drop);             
    SKILL_EFFECT(1910, effect_1910_boost_hood_double);        
    SKILL_EFFECT(717, effect_717_drain_window);               
    SKILL_EFFECT(602, effect_602_attack_drop_window);         
