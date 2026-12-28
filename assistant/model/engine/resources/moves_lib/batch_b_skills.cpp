#include <utils/sbs_rand.h>
#include "foe_bound.h"
#include "../damage_amp.h"
#include "ade_d43d5761_carrier.h"
#include "feedback_reset.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "use_window.h"
#include "limited_skill.h"
#include "damage_conversion.h"

#include <abnormal-system/abnormal-types.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

 

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
int batch_b_defeated_foe_slot(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return -1;
    }
    const int foe = 1 - owner;
    const int foe_slot = ctx->on_stage[foe];
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp > 0) {
        return -1;
    }
    if (ctx->last_damage_actor[foe][foe_slot] != owner) {
        return -1;
    }
    return foe_slot;
}

 
bool batch_b_is_first_side(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const bool first_is_0 = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_1;
    return owner == 0 ? first_is_0 : !first_is_0;
}

 
int batch_b_selected_skill_index(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    if (ctx->roundChoice[side][0] != 1  ) {
        return -1;
    }
    const int idx = ctx->roundChoice[side][1];
    const int count = static_cast<int>(
        ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills.size());
    return (idx >= 0 && idx < count) ? idx : -1;
}

 
std::vector<int> batch_b_pick_random_stats(BattleContext* ctx, int rule, int actor,
                                               int target, int want) {
    std::vector<int> all{0, 1, 2, 3, 4, 5};
    if (want >= static_cast<int>(all.size())) {
        return all;
    }
     
    for (int i = 0; i < want; ++i) {
        const int j = choose_skill_range(*ctx, rule, 0, actor, target, i, static_cast<int>(all.size()) - 1);
        std::swap(all[static_cast<std::size_t>(i)], all[static_cast<std::size_t>(j)]);
    }
    all.resize(static_cast<std::size_t>(want));
    return all;
}

 
void batch_b_zero_random_pp_slots(BattleContext* ctx, int rule, int subsite, int target,
                                  int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return;
    }
    std::vector<int> slots{0, 1, 2, 3, 4};
    const int n = std::min(want, static_cast<int>(slots.size()));
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, rule, subsite, actor, target, i, static_cast<int>(slots.size()) - 1);
        std::swap(slots[static_cast<std::size_t>(i)], slots[static_cast<std::size_t>(j)]);
        (void)g_core->pp_zero_slot(ctx, target, slots[static_cast<std::size_t>(i)], actor);
    }
}

 
bool batch_b_apply_anomaly(BattleContext* ctx, int target, int anomaly, int actor, int chance) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return false;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), actor, chance, ChanceSource::Skill);
    return anomaly_triggered(r);
}

 
constexpr int kKeyBase = 77000000;
 
constexpr int kWatch67Arm = kKeyBase + 670;      
constexpr int kWatch67Watch = kKeyBase + 672;    
constexpr int kWatch185Arm = kKeyBase + 1850;    
constexpr int kWatch185Watch = kKeyBase + 1852;  
constexpr int kLedger807Base = kKeyBase + 8070;  
constexpr int kIntercept561Arm = kKeyBase + 5610;     
constexpr int kIntercept1463Arm = kKeyBase + 14630;   

 
 
 
 
 
 
EffectResult effect_1_after_action(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || args.int_args[2] != ctx->roundCount
        || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (ctx->ws.resolvedDamage.attackerId != owner) {
        return EffectResult::kOk;    
    }
    const int dealt = ctx->ws.resolvedDamage.final;
    if (dealt > 0) {
        (void)g_core->heal_amount(ctx, owner, dealt / 2);    
    }
    return EffectResult::kOk;
}

EffectResult effect_1_drain_half(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, 1 - owner, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1, 0, owner, -1, EffectArgs(payload), &effect_1_after_action);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 1;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_38_reduce_max_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->reduce_max_hp_flat) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || points <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->reduce_max_hp_flat(ctx, opp, ctx->on_stage[opp], points,  1);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_55_swap_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 2; ++i) {
        std::swap(ctx->ws.view_elementalAttributes[owner][i],
                  ctx->ws.view_elementalAttributes[opp][i]);
    }
    return EffectResult::kOk;
}

EffectResult effect_55_reverse_element(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
    effect_55_swap_tick(ctx, EffectArgs(std::vector<int>{owner, 1 - owner}));
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 55, rounds,
                          {owner, 1 - owner}, &effect_55_swap_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
EffectResult effect_63_reflect_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_drop
        || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    int neg_slots[6];
    int neg_lvl[6];
    int neg_count = 0;
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            neg_slots[neg_count] = i;
            neg_lvl[neg_count] = ctx->ability_levels[owner][i];
            ++neg_count;
        }
    }
    if (neg_count == 0) {
        return EffectResult::kOk;    
    }
     
    if (ctx->resolve_immunity(opp, ImmunityType::STAT_DROP, ctx->currentState)) {
        ctx->plugin_storage[63000063 + owner] = 3;
        return EffectResult::kOk;
    }
     
    bool any_landed = false;
    for (int i = 0; i < neg_count; ++i) {
        const auto r = g_core->stat_drop(ctx, opp, neg_slots[i], -neg_lvl[i], owner);
        if (r == StatDropResult::SUCCESS) {
            any_landed = true;
        }
    }
     
    if (any_landed) finish_drop_feedback(ctx, owner, true);
    ctx->plugin_storage[63000063 + owner] = any_landed ? 1 : 2;
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_64_status_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const bool statused = (g_core && g_core->has_active_anomaly)
        && (g_core->has_active_anomaly(ctx, owner, static_cast<int>(AbnormalStatusId::Burn))
            || g_core->has_active_anomaly(ctx, owner,
                                          static_cast<int>(AbnormalStatusId::Frostbite))
            || g_core->has_active_anomaly(ctx, owner,
                                          static_cast<int>(AbnormalStatusId::Poison)));
    if (statused) {
        amp_extra(ctx, owner, 100);    
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_66_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (batch_b_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

EffectResult effect_66_heal_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    Effect e(66, 0, owner, 1, EffectArgs(std::vector<int>{owner, 1 - owner, args.int_args[2]}),
             &effect_66_kill_probe);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                 owner,  1, ctx->roundCount);
    ce->source_id_ = 66;
    ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, owner, std::move(ce));
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_67_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (batch_b_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kWatch67Arm + owner] = 1;
    return EffectResult::kOk;
}

EffectResult effect_67_cut_next_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = 1 - owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    {
        Effect e(67, 0, owner, 1, EffectArgs(std::vector<int>{owner, opp}),
                 &effect_67_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                     owner,  1, ctx->roundCount);
        ce->source_id_ = 67;
        ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, owner, std::move(ce));
    }
     
    if (!ctx->plugin_storage.count(kWatch67Watch + owner)) {
        const int denom = args.int_args[2];
        if (denom <= 0 || !g_core->reduce_max_hp_flat) {
            return EffectResult::kOk;
        }
        ctx->plugin_storage.emplace(kWatch67Watch + owner, 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner, opp, denom](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != opp) {
                    return;
                }
                auto it = c->plugin_storage.find(kWatch67Arm + owner);
                if (it == c->plugin_storage.end()) {
                    return;
                }
                const int* armed = std::any_cast<int>(&it->second);
                if (!armed || *armed == 0) {
                    return;
                }
                c->plugin_storage[kWatch67Arm + owner] = 0;    
                if (g_core && g_core->reduce_max_hp_flat) {
                    const int slot = c->on_stage[opp];
                    const int max_hp =
                        c->seerRobot[opp].elfPets[slot].numericalBase[NumericalPropertyIndex::HP];
                    (void)g_core->reduce_max_hp_flat(c, opp, slot, max_hp / denom,  1);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_89_lifesteal_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, rounds,  false,
        [owner, denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.amount <= 0) {
                return;
            }
            if (g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(c, owner, ev.amount / denom);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_94_petrify(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || chance <= 0) {
        return EffectResult::kOk;
    }
    (void)batch_b_apply_anomaly(ctx, opp, static_cast<int>(AbnormalStatusId::Petrify), owner,
                                chance);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_102_paralyze_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, opp, static_cast<int>(AbnormalStatusId::Paralysis))) {
        return EffectResult::kOk;
    }
    const int view = ctx->ws.skill_power_view[owner];
    if (view > 0) {
        ctx->ws.skill_power_view[owner] = view * 2;    
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_106_special_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int idx = batch_b_selected_skill_index(ctx, opp);
    if (idx < 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).skills[static_cast<std::size_t>(idx)].type == SkillType::Special) {
        ctx->ws.hit_rate_mod[opp] = 0.0f;    
    }
    return EffectResult::kOk;
}

EffectResult effect_106_special_miss(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    if (!ctx->is_second_mover(owner)) {
        effect_106_special_miss_tick(ctx, EffectArgs(std::vector<int>{owner, 1 - owner}));
    }
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 106, rounds,
                          {owner, 1 - owner}, &effect_106_special_miss_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_128_damage_to_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    damage_conversion::install_rounds(ctx, owner, 128, ctx->round_effect_start_round(owner, rounds), rounds,  true);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_155_rest_full(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
    }
    if (g_core->clear_stat_drops) {
        (void)g_core->clear_stat_drops(ctx, owner);
    }
    if (g_core->apply_anomaly) {
        (void)g_core->apply_anomaly(ctx, owner, static_cast<int>(AbnormalStatusId::Sleep),
                                    rounds, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_165_def_spdef_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[3];
    if (owner < 0 || owner > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(ctx, owner,  2, delta);
    (void)g_core->stat_change(ctx, owner,  3, delta);
    return EffectResult::kOk;
}

EffectResult effect_165_def_spdef_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 165, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3]},
                          &effect_165_def_spdef_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_185_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (batch_b_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, opp, anomaly)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[kWatch185Arm + owner] = 1;
    return EffectResult::kOk;
}

EffectResult effect_185_carry_status_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = 1 - owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    {
        Effect e(185, 0, owner, 1,
                 EffectArgs(std::vector<int>{owner, opp, args.int_args[2]}),
                 &effect_185_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                     owner,  1, ctx->roundCount);
        ce->source_id_ = 185;
        ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, owner, std::move(ce));
    }
     
    if (!ctx->plugin_storage.count(kWatch185Watch + owner)) {
        const int anomaly = args.int_args[2];
        ctx->plugin_storage.emplace(kWatch185Watch + owner, 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner, opp, anomaly](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != opp) {
                    return;
                }
                auto it = c->plugin_storage.find(kWatch185Arm + owner);
                if (it == c->plugin_storage.end()) {
                    return;
                }
                const int* armed = std::any_cast<int>(&it->second);
                if (!armed || *armed == 0) {
                    return;
                }
                c->plugin_storage[kWatch185Arm + owner] = 0;    
                (void)batch_b_apply_anomaly(c, opp, anomaly, owner, 100);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_198_random_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || count <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    for (const int slot : batch_b_pick_random_stats(ctx, 198, owner, opp, count)) {
        (void)g_core->stat_drop(ctx, opp, slot, amount, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_440_pp_cost_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int multiplier = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || multiplier <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.round_pp_multiplier[opp] = multiplier;
    return EffectResult::kOk;
}

EffectResult effect_440_pp_cost_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    const int target = 1 - owner;
    const int start = ctx->round_effect_start_round(owner, rounds);
    const std::vector<int> tick{owner, target, rounds, args.int_args[3]};
    if (start == ctx->roundCount) {
        ctx->ws.count_round_slots(target, -1);
        effect_440_pp_cost_tick(ctx, EffectArgs(tick));
        ctx->ws.count_round_slots(target, 1);
    }
    foe_bound::round(ctx, owner, State::BATTLE_ROUND_START, 440, rounds, start,
                     tick, &effect_440_pp_cost_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_599_category_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int category = args.int_args[3];
    const int pct = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (category == 0 || category == 1) {
        const int idx = batch_b_selected_skill_index(ctx, opp);
        if (idx < 0) {
            return EffectResult::kOk;
        }
        const SkillType type =
            ctx->getPet(opp).skills[static_cast<std::size_t>(idx)].type;
        const bool physical = (type == SkillType::Physical);
        if ((category == 0) != physical) {
            return EffectResult::kOk;    
        }
    }
    int(&slots)[2][4] = ctx->ws.damage_reduce_add;    
    for (int i = 0; i < 4; ++i) {
        if (slots[owner][i] == 0) {
            slots[owner][i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_599_category_reduce(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    if (!ctx->is_second_mover(owner)) {
        effect_599_category_reduce_tick(ctx,
            EffectArgs(std::vector<int>{owner, 1 - owner, rounds, args.int_args[3],
                                        args.int_args[4]}));
    }
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 599, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3], args.int_args[4]},
                          &effect_599_category_reduce_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_620_crit_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int sixteenths = args.int_args[3];
    if (owner < 0 || owner > 1 || sixteenths == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.crit_rate_add[owner] += static_cast<float>(sixteenths) * 100.0f / 16.0f;
    return EffectResult::kOk;
}

EffectResult effect_620_crit_up_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (!ctx->is_second_mover(owner)) {
        effect_620_crit_up_tick(ctx,
            EffectArgs(std::vector<int>{owner, 1 - owner, rounds, args.int_args[3]}));
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 620, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3]},
                          &effect_620_crit_up_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_626_random_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    const int delta = args.int_args[3];
    if (owner < 0 || owner > 1 || count <= 0 || delta == 0) {
        return EffectResult::kOk;
    }
    for (const int slot : batch_b_pick_random_stats(ctx, 626, owner, owner, count)) {
        (void)g_core->stat_change(ctx, owner, slot, delta);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_660_clear_and_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    int cleared = 0;
    if (code == 0) {
        cleared = g_core->clear_stat_boosts_as ? g_core->clear_stat_boosts_as(ctx, opp, owner) : 0;
    } else if (code == 1) {
        cleared = g_core->clear_stat_drops ? g_core->clear_stat_drops(ctx, owner) : 0;
    } else {
        return EffectResult::kOk;
    }
    if (cleared > 0 && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) * pct / 100);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_931_drain_then_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || slots <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    batch_b_zero_random_pp_slots(ctx, 931, 0, opp, slots, owner);
    return EffectResult::kOk;
}


 
 
 

 
EffectResult jiyuan_priority_down_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int down = args.int_args[2];
    if (opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[opp] -= down;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_111_level_scaled_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->fixed_damage(ctx, opp,  200);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_880_priority_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int up = args.int_args[2];
    if (owner < 0 || owner > 1 || up <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += up;
    return EffectResult::kOk;
}

EffectResult effect_880_break_rounds_priority_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int up = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || up <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 880,
                                 1, {owner, opp, up}, &effect_880_priority_up_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_884_seal_next_skill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->seal_skill(ctx,  owner,  opp,  884,
                              true,  true,  1,
                              0,  true,  -1,
                             EffectScope::ON_STAGE,  false,
                              100,  false);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1039_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    if (owner < 0 || owner > 1 || denom <= 0 || bucket_acting_side(ctx) != owner
        || !used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (low_denom > 0 && ctx->getPet(owner).hp < max_hp_of(ctx, owner) / low_denom) {
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));    
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

EffectResult effect_1039_heal_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, 1 - owner, rounds, args.int_args[3],
                                   args.int_args[4]};
    register_round_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1039, rounds,
                          payload, &effect_1039_heal_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1039, rounds,
                          payload, &effect_1039_heal_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_788_clear_then_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         rounds,  788,
                         false, EffectScope::ON_STAGE,
                         0,  788);
    return EffectResult::kOk;
}

 
 
EffectResult effect_606_hp_compare_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int mine = ctx->getPet(owner).hp;
    const int theirs = ctx->getPet(opp).hp;
    bool hit = false;
    if (code == 0) {
        hit = mine > theirs;     
    } else if (code == 1) {
        hit = mine < theirs;     
    } else {
        return EffectResult::kOk;
    }
    if (hit) amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1176_chance_multiply(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int multiplier = args.int_args[3];
    const int fixed = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1176, 0, owner, opp, chance)) {
        if (multiplier > 1) {
            int(&slots)[2][4] = ctx->ws.damage_add_extra_mul;
            for (int i = 0; i < 4; ++i) {
                if (slots[owner][i] == 0) {
                    slots[owner][i] = (multiplier - 1) * 100;    
                    break;
                }
            }
        }
        return EffectResult::kOk;
    }
    if (fixed > 0 && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, fixed);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1010_damage_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    return EffectResult::kOk;
}

EffectResult effect_1010_clear_then_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1010, rounds,
                                {owner, opp, rounds, args.int_args[3]},
                                &effect_1010_damage_up_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_868_break_boosts_priority_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int down = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 868,
                                 1, {owner, opp, down},
                                &jiyuan_priority_down_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_864_deferred_reflect_arm(BattleContext* ctx, const EffectArgs& args) {
     
     
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  1,
         false,
        [owner, denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor != 1 - owner || ev.amount <= 0) {
                return;
            }
            if (g_core && g_core->fixed_damage) {
                (void)g_core->fixed_damage(c, 1 - owner, ev.amount / denom);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult effect_864_reflect_if_no_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
     
    const std::vector<int> payload{owner, 1 - owner, rounds, denom};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(864, 0, owner, 0, EffectArgs(payload),
                     [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                         if (!c || !a.int_args || a.int_count < 4) {
                             return EffectResult::kOk;
                         }
                         const int self = a.int_args[0];
                         if (bucket_acting_side(c) != self
                             || batch_b_defeated_foe_slot(c, self) >= 0) {
                             return EffectResult::kOk;    
                         }
                          
                         register_next_rounds_effect(
                             c, State::BATTLE_ROUND_START, self, 864, a.int_args[2],
                             {self, 1 - self, a.int_args[3]},
                             &effect_864_deferred_reflect_arm);
                         return EffectResult::kOk;
                     });
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 864;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
void carry_807_history(BattleContext* ctx, int owner, int, int) {
    limited_skill::watch(ctx, owner, 807, EventType::EVENT_TAKE_DAMAGE, WatcherScope::TEAM, 0,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1 - owner && ev.target == owner && ev.amount > 0) {
                c->plugin_storage[kLedger807Base + owner] = ev.amount;
            }
            return false;
        });
}

EffectResult effect_807_fixed_from_foe_last(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    int last = 0;
    if (const auto it = ctx->plugin_storage.find(kLedger807Base + owner);
        it != ctx->plugin_storage.end()) {
        if (const int* v = std::any_cast<int>(&it->second)) {
            last = *v;
        }
    }
    if (last > 0 && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, last);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_861_pp_down_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int down = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    (void)g_core->pp_reduce(ctx, opp, down);
    return EffectResult::kOk;
}

EffectResult effect_861_pp_down_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_use_window<effect_861_pp_down_tick>(ctx, State::BATTLE_ROUND_END, owner, 861, rounds,
        {owner, 1 - owner, rounds, args.int_args[3]});
    return EffectResult::kOk;
}

 
 
EffectResult effect_756_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || chance <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    (void)batch_b_apply_anomaly(ctx, opp, anomaly, owner, chance);
    return EffectResult::kOk;
}


 
 
 

 
EffectResult effect_438_chance_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 438, 0, owner, owner, chance)) {
        (void)heal_max_hp_fraction(ctx, owner, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_765_boost_ban(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts_as)
        return EffectResult::kOk;
    const int owner = args.int_args[0], opp = args.int_args[1], rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp != 1 - owner || rounds <= 0) return EffectResult::kOk;
    foe_bound::round(ctx, owner, State::BATTLE_OLD_ROUND_END_2, 765, rounds, ctx->roundCount,
                     {owner, opp}, [](BattleContext* c, const EffectArgs& a) {
                         g_core->clear_stat_boosts_as(c, a.int_args[1], a.int_args[0]);
                         return EffectResult::kOk;
                     });
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1500_combo_cap(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || cap <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).shield_bank_.total() <= 0) {
        return EffectResult::kOk;    
    }
     
    const int low = args.int_args[2];
    if (low > 0 && cap >= low) {
        ctx->ws.combo_view[owner] = choose_skill_range(*ctx, 1500, 0, owner, 1 - owner, low, cap);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1528_true_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_true_damage(ctx, opp, amount, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1529_clear_then_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->deal_true_damage) {
        (void)g_core->deal_true_damage(ctx, opp, amount, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1530_predator_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (!is_predator(ctx, owner)) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_true_damage(ctx, opp, amount, owner);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1235_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[3];
    const int slots = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1235, 0, owner, opp, chance)) {
        ctx->ws.dodge_rate[owner] = 1.0f;    
    }
     
    limited_skill::watch(ctx, owner, 1235, EventType::EVENT_HIT, WatcherScope::ON_STAGE, 1,
        [owner, opp, slots](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp) return false;
            batch_b_zero_random_pp_slots(c, 1235, 1, opp, slots, owner);
            return true;
        });
    return EffectResult::kOk;
}

EffectResult effect_1235_dodge_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->round_effect_start_round(owner, rounds) == ctx->roundCount) {
        effect_1235_dodge_tick(ctx, EffectArgs(std::vector<int>{
            owner, 1 - owner, rounds, args.int_args[3], args.int_args[4]}));
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1235, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3], args.int_args[4]},
                          &effect_1235_dodge_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1655_pp_restore_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int points = args.int_args[4];
    if (owner < 0 || owner > 1 || points <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->pp_restore(ctx, owner, points,  false);
    return EffectResult::kOk;
}

EffectResult effect_1655_pp_restore_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1655, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3], args.int_args[4]},
                          &effect_1655_pp_restore_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_565_first_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0 || !batch_b_is_first_side(ctx, owner)) {
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
EffectResult effect_148_second_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int stat = args.int_args[2];
    const int chance = args.int_args[3];
    const int delta = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || stat < 0 || stat > 5
        || batch_b_is_first_side(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 148, 0, owner, opp, chance) && delta != 0) {
        (void)g_core->stat_drop(ctx, opp, stat, std::abs(delta), owner);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2145_transfer_anomalies(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    std::vector<int> mine;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly && g_core->has_active_anomaly(ctx, owner, id)) {
            mine.push_back(id);
        }
    }
    if (mine.empty() || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    if (g_core->dispel_active_anomalies(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
     
    if (g_core->apply_anomaly) {
        for (const int id : mine) {
            (void)batch_b_apply_anomaly(ctx, opp, id, owner, 100);
        }
    }
     
     
    const int start = ctx->round_effect_start_round(owner, rounds);
    foe_bound::seal(ctx, owner, 2145, SealKind::SEAL_ATTRIBUTE_HIT, rounds, true, start);
     
    for (State st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        foe_bound::round(ctx, owner, st, 2145, rounds, start, {owner, start},
            [](BattleContext* c, const EffectArgs& a) {
                if (c->roundCount >= a.int_args[1])
                    c->rule_center_.grant_hit_invalid(a.int_args[0], -1, 2145,
                        static_cast<int>(HitInvalidMode::kEffectsOnly), 0, false,
                        EffectScope::TEAM, 0, 1, c->roundCount);
                return EffectResult::kOk;
            });
    }
    return EffectResult::kOk;
}

 
 
 
constexpr int kHealReduction761 = kKeyBase + 7610;
void clear_761(BattleContext* c, int owner) {
    const auto it = c->plugin_storage.find(kHealReduction761 + owner);
    if (it == c->plugin_storage.end()) return;
    c->heal_mod_pct[1-owner] += any_int_or(it->second);
    c->plugin_storage.erase(it);
}

EffectResult apply_761_heal_reduce(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) return EffectResult::kOk;
    const int owner = args.int_args[0], opp = args.int_args[1];
    const int rounds = args.int_args[2], pct = args.int_args[3];
    if (owner < 0 || owner > 1 || opp != 1-owner || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    clear_761(ctx, owner);
    const int start = ctx->round_effect_start_round(owner, rounds);
    const int end = start + rounds - 1;
    if (start == ctx->roundCount) {
        ctx->heal_mod_pct[opp] -= pct;
        ctx->plugin_storage[kHealReduction761 + owner] = pct;
    }
    foe_bound::round(ctx, owner, State::BATTLE_ROUND_START, 761, rounds, start, {owner, pct},
        [](BattleContext* c, const EffectArgs& a) {
            const int source = a.int_args[0];
            if (!c->plugin_storage.count(kHealReduction761 + source)) {
                c->heal_mod_pct[1-source] -= a.int_args[1];
                c->plugin_storage[kHealReduction761 + source] = a.int_args[1];
            }
            return EffectResult::kOk;
        });
    foe_bound::round(ctx, owner, State::BATTLE_ROUND_END, 761, rounds, start, {owner, end},
        [](BattleContext* c, const EffectArgs& a) {
            if (c->roundCount == a.int_args[1]) clear_761(c, a.int_args[0]);
            return EffectResult::kOk;
        });
    const int duration = end - ctx->roundCount + 1;
     
    limited_skill::watch(ctx, opp, 761, EventType::EVENT_BREAK, WatcherScope::ON_STAGE, duration,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != opp) return false;
            clear_761(c, owner);
            limited_skill::cancel(c, opp, 761, EventType::EVENT_ENTER_STAGE);
            return true;
        });
    limited_skill::watch(ctx, opp, 761, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, duration,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp) return false;
            c->plugin_storage.erase(kHealReduction761 + owner);
            return true;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_761_heal_reduce(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) return EffectResult::kOk;
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) return EffectResult::kOk;
    if (ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute))
        return apply_761_heal_reduce(ctx, args);
    const auto st = ctx->is_second_mover(owner) ? State::BATTLE_SECOND_AFTER_ACTION
                                               : State::BATTLE_FIRST_AFTER_ACTION;
    Effect e(761, 0, owner, 0, EffectArgs(std::vector<int>(args.int_args, args.int_args + 4)),
             &apply_761_heal_reduce);
    auto node = std::make_unique<ContinuousEffect>(e, st, owner, 1, ctx->roundCount);
    node->once_ = true;
    ctx->register_skill_effect(st, owner, std::move(node));
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_561_dodge_death(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!g_core->register_death_interceptor || !g_core->reset_hp) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kIntercept561Arm + owner] = ctx->roundCount;    
     
    g_core->register_death_interceptor(
        ctx, DeathInterceptor{ 561,  owner,
                               false,
                              [owner](BattleContext* c, int side, int slot, int actor,
                                      DefeatCause cause) -> bool {
                                  (void)actor;
                                  (void)cause;
                                  if (side != owner || !batch_b_is_first_side(c, owner)) {
                                      return false;
                                  }
                                   
                                  const auto it = c->plugin_storage.find(kIntercept561Arm + owner);
                                  if (it == c->plugin_storage.end()) {
                                      return false;
                                  }
                                  const int* arm = std::any_cast<int>(&it->second);
                                  if (!arm || *arm != c->roundCount) {
                                      return false;
                                  }
                                  if (!g_core->reset_hp) {
                                      return false;
                                  }
                                  (void)g_core->reset_hp(c, owner, 100);
                                  return true;
                              }});
     
    Effect off(561, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
               [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                   if (c && g_core && g_core->remove_death_interceptors && a.int_args
                       && a.int_count >= 1) {
                       g_core->remove_death_interceptors(c, 561);
                   }
                   return EffectResult::kOk;
               });
    auto ce = std::make_unique<ContinuousEffect>(off, State::BATTLE_OLD_ROUND_END_1, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 561;
    ctx->register_skill_effect(State::BATTLE_OLD_ROUND_END_1, owner, std::move(ce));
    return EffectResult::kOk;
}

 
 
EffectResult effect_587_defeat_punish(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || amount <= 0
        || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount, rounds,  false,
        [owner, amount](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor != 1 - owner) {
                return;
            }
            if (g_core && g_core->deal_true_damage) {
                const int loss = std::min(amount, c->getPet(1 - owner).hp - 1);
                if (loss > 0) (void)g_core->deal_true_damage(c, 1 - owner, loss, 1 - owner);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 587);
    return EffectResult::kOk;
}

 
EffectResult effect_524_defeat_fatigue(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int fatigue_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || fatigue_rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount, rounds,  false,
        [owner, fatigue_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor != 1 - owner) {
                return;
            }
            if (g_core && g_core->apply_anomaly) {
                (void)g_core->apply_anomaly(c, 1 - owner,
                                            static_cast<int>(AbnormalStatusId::Fatigue),
                                            fatigue_rounds, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1140_attack_punish_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < args.int_args[2]) return EffectResult::kOk;
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (!executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    (void)batch_b_apply_anomaly(ctx, opp, anomaly, owner, 100);
    return EffectResult::kOk;
}

EffectResult effect_1140_attack_punish(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1140, rounds,
                          {owner, 1 - owner, ctx->round_effect_start_round(owner, rounds), args.int_args[3]},
                          &effect_1140_attack_punish_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_877_first_all_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || delta == 0 || !batch_b_is_first_side(ctx, owner)) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, delta);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1207_double_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
     
    int before[BattleContext::kAbilityLevelSlotCount] = {0};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        before[i] = ctx->ability_levels[owner][i];
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core->stat_change) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            const int gained = ctx->ability_levels[owner][i] - before[i];
            if (gained > 0) {
                (void)g_core->stat_change(ctx, owner, i, gained);
            }
        }
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1207,
                                rounds, {owner, opp, down},
                                &jiyuan_priority_down_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1171_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    int(&slots)[2][4] = ctx->ws.damage_reduce_flat;
    for (int i = 0; i < 4; ++i) {
        if (slots[owner][i] == 0) {
            slots[owner][i] = amount;
            break;
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_1171_reduce_if_no_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, 1 - owner, rounds, amount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1171, 0, owner, 0, EffectArgs(payload),
                     [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                         if (!c || !a.int_args || a.int_count < 4) {
                             return EffectResult::kOk;
                         }
                         const int self = a.int_args[0];
                         if (bucket_acting_side(c) != self
                             || batch_b_defeated_foe_slot(c, self) >= 0) {
                             return EffectResult::kOk;
                         }
                         register_next_rounds_effect(
                             c, State::BATTLE_ROUND_START, self, 1171, a.int_args[2],
                             {self, 1 - self, a.int_args[3]}, &effect_1171_reduce_tick);
                         return EffectResult::kOk;
                     });
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1171;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_126_atk_speed_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[3];
    if (owner < 0 || owner > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(ctx, owner,  0, delta);
    (void)g_core->stat_change(ctx, owner,  4, delta);
    return EffectResult::kOk;
}

EffectResult effect_126_atk_speed_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {    
        effect_126_atk_speed_tick(ctx, EffectArgs(std::vector<int>{
            owner, 1 - owner, rounds, args.int_args[3]}));
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 126, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3]},
                          &effect_126_atk_speed_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_187_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

EffectResult effect_187_heal_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 187, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3]},
                          &effect_187_heal_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_502_direct_cut_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (!used_skill_this_round(ctx, owner) || ctx->ws.raw_attack_damage[owner] <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, max_hp_of(ctx, opp) / denom);
    }
    return EffectResult::kOk;
}

EffectResult effect_502_direct_cut_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 502, rounds,
                          {owner, 1 - owner, rounds, args.int_args[3]},
                          &effect_502_direct_cut_tick);
    return EffectResult::kOk;
}

STATE_DISPLAY(115400, "使用技能附伤结算轮", "int")
 
EffectResult effect_1154_extra_fixed_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
    auto& mem = ctx->getPet(owner).on_stage_storage;
    if (mem.contains(115400) && any_int_or(mem.at(115400)) == ctx->roundCount)
        return EffectResult::kOk;
    mem[115400] = ctx->roundCount;
     
    const bool percent=args.int_args[4]==1;
    int dmg=percent ? int(1LL*max_hp_of(ctx,opp)*amount/100) : amount;
    if (ctx->getPet(owner).hp < ctx->getPet(opp).hp) {
        dmg *= 2;
    }
    if(percent){
        g_core->deal_pink_damage(ctx,opp,dmg,DamageKind::PERCENT_VALUE,owner);
    } else if (g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, dmg);
    }
    return EffectResult::kOk;
}

EffectResult effect_1154_extra_fixed_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    effect_1154_extra_fixed_tick(ctx, args);
    for (auto st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        register_window_from_now(ctx, st, owner, 1154, rounds,
                                 {owner, 1 - owner, rounds, args.int_args[3], args.int_args[4]},
                                 effect_1154_extra_fixed_tick);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1351_hood_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    const int times = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0 || times <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).hood_bank_.add( 0, amount,  1351,
                                       0);
    limited_skill::watch(ctx, owner, 1351, EventType::EVENT_SHIELD_BROKEN, WatcherScope::ON_STAGE, 0,
        [owner, opp, times](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || c->getPet(owner).hood_bank_.quantity_of(1351) > 0)
                return false;
            if (g_core && g_core->seal_skill) {
                const int grant = g_core->seal_skill(c, owner, opp,  1351,
                                                      false,  true,
                                                      times,
                                                      0,
                                                      false,  -1,
                                                     EffectScope::ON_STAGE,
                                                      false,
                                                      100,
                                                      false);
                (void)grant;
            }
            return true;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1138_break_branch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) return EffectResult::kOk;
    if (!batch_b_apply_anomaly(ctx, opp, args.int_args[3], owner, args.int_args[2])) {
        (void)batch_b_apply_anomaly(ctx, opp, args.int_args[5], owner, args.int_args[4]);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_871_floor_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int floor = args.int_args[2];
    if (owner < 0 || owner > 1 || floor <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_floor[owner] = floor;    
    return EffectResult::kOk;
}

EffectResult effect_871_floor_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 871, rounds,
                                {owner, 1 - owner, args.int_args[3]},
                                &effect_871_floor_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_540_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner >= 0 && owner <= 1) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

EffectResult effect_540_second_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0 || batch_b_is_first_side(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->ws.must_crit[owner] = true;    
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 540, rounds,
                                {owner, 1 - owner, rounds}, &effect_540_must_crit_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_723_second_priority_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0 || down <= 0) {
        return EffectResult::kOk;
    }
    if (batch_b_is_first_side(ctx, owner)) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 723, rounds,
                                {owner, opp, down}, &jiyuan_priority_down_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_834_boost_lost_watch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0 || seal_rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_CHANGED, owner, ctx->roundCount, rounds,  false,
        [owner, opp, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.level_delta >= 0) {
                return;
            }
            const int before = ev.level_after - ev.level_delta;
            if (before <= 0 || ev.level_after > 0) {
                return;    
            }
            if (g_core && g_core->seal_skill) {
                foe_bound::in_rounds(c, owner, 834, SealKind::SEAL_ATTRIBUTE, seal_rounds, true);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1770_war_soul(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::DAMAGE, coverage_all(),  0,
                         0,  0,
                         false, EffectScope::ON_STAGE,
                         1,  1770);
     
    limited_skill::watch(ctx,owner,1770,EventType::EVENT_HIT,WatcherScope::ON_STAGE,0,
        [owner,opp](BattleContext* c,const BattleEvent& ev) {
            if(ev.actor!=opp || ev.target!=owner)return false;
            const int idx=batch_b_selected_skill_index(c,opp);
            if(idx<0)return false;
            const auto& used=c->getPet(opp).skills[idx];
            if(used.type==SkillType::Attribute)return false;
            if(used.pp==used.maxPP)c->grant_immunity(owner,ImmunityType::PINK_DAMAGE,
                coverage_all(),0,0,0,false,EffectScope::ON_STAGE,1,1770);
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1025_drain_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx, opp, owner) <= 0) {
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
EffectResult effect_983_all_up_if_no_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || delta == 0 || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (batch_b_defeated_foe_slot(ctx, owner) >= 0) {
        return EffectResult::kOk;    
    }
    all_stats_up(ctx, owner, delta);
    return EffectResult::kOk;
}

EffectResult effect_983_register_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, 1 - owner, args.int_args[2]};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(983, 0, owner, 0, EffectArgs(payload), &effect_983_all_up_if_no_kill);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 983;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1099_clear_then_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  1099,
                         false, EffectScope::ON_STAGE,
                         counts,  1099);
    return EffectResult::kOk;
}

 
 
EffectResult effect_799_heal_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    int heal = max_hp_of(ctx, owner) / denom;
    if (low_denom > 0 && 1LL * ctx->getPet(owner).hp * low_denom < max_hp_of(ctx, owner)) {
        heal *= 2;    
    }
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, heal);
    }
    const int healed = ctx->ws.last_heal_amount[owner];
    if (healed > 0 && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1568_ignore_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.ignore_shield[owner] = true;    
    return EffectResult::kOk;
}

 
EffectResult effect_1113_clear_self_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->clear_stat_boosts_as(ctx, owner, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_2144_switch_lock_both(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    for (const int target : {0, 1}) {
        ctx->rule_center_.grant_switch_lock(owner,  2144, target,
                                            rounds, ctx->round_effect_start_round(
                                                owner, rounds, EffectWindowKind::NextRounds));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1603_chance_pp_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1603, 0, owner, opp, chance)) {
        (void)g_core->pp_reduce(ctx, opp, amount);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1463_dodge_death(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->register_death_interceptor) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kIntercept1463Arm + owner] = ctx->roundCount;
    g_core->register_death_interceptor(
        ctx, DeathInterceptor{ 1463,  owner,
                               false,
                              [owner](BattleContext* c, int side, int slot, int actor,
                                      DefeatCause cause) -> bool {
                                  (void)slot;
                                  (void)actor;
                                  (void)cause;
                                  if (side != owner || !batch_b_is_first_side(c, owner)) {
                                      return false;
                                  }
                                  const auto it = c->plugin_storage.find(kIntercept1463Arm + owner);
                                  if (it == c->plugin_storage.end()) {
                                      return false;
                                  }
                                  const int* arm = std::any_cast<int>(&it->second);
                                  if (!arm || *arm != c->roundCount) {
                                      return false;
                                  }
                                  if (!g_core->heal_amount || !g_core->dispel_active_anomalies
                                      || !g_core->clear_stat_drops) {
                                      return false;
                                  }
                                  (void)g_core->heal_amount(c, owner, max_hp_of(c, owner));
                                  (void)g_core->dispel_active_anomalies(c, owner);
                                  (void)g_core->clear_stat_drops(c, owner);
                                  return c->getPet(owner).hp > 0;
                              }});
    Effect off(1463, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
               [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                   if (c && g_core && g_core->remove_death_interceptors && a.int_args
                       && a.int_count >= 1) {
                       g_core->remove_death_interceptors(c, 1463);
                   }
                   return EffectResult::kOk;
               });
    auto ce = std::make_unique<ContinuousEffect>(off, State::BATTLE_OLD_ROUND_END_1, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 1463;
    ctx->register_skill_effect(State::BATTLE_OLD_ROUND_END_1, owner, std::move(ce));
    return EffectResult::kOk;
}

 
 
EffectResult effect_2163_break_or_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || slots <= 0) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::IMMUNE) {
        return EffectResult::kOk;
    }
    batch_b_zero_random_pp_slots(ctx, 2163, 0, opp, slots, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1711_clear_drops_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_drops || g_core->clear_stat_drops(ctx, owner) <= 0) {
        return EffectResult::kOk;
    }
    (void)batch_b_apply_anomaly(ctx, opp, anomaly, owner, chance);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1868_switch_branch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[opp][0] == 0  ) {
        (void)batch_b_apply_anomaly(ctx, opp, args.int_args[3], owner, args.int_args[2]);
    } else {
        (void)batch_b_apply_anomaly(ctx, opp, args.int_args[5], owner, args.int_args[4]);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1, effect_1_drain_half);
SKILL_EFFECT(38, effect_38_reduce_max_hp);
SKILL_EFFECT(55, effect_55_reverse_element);
SKILL_EFFECT(63, effect_63_reflect_drops);
SKILL_EFFECT(64, effect_64_status_amp);
SKILL_EFFECT(66, effect_66_heal_on_kill);
SKILL_EFFECT(67, effect_67_cut_next_on_kill);
SKILL_EFFECT(89, effect_89_lifesteal_window);
SKILL_EFFECT(94, effect_94_petrify);
SKILL_EFFECT(102, effect_102_paralyze_power);
SKILL_EFFECT(106, effect_106_special_miss);
SKILL_EFFECT(128, effect_128_damage_to_hp);
SKILL_EFFECT(155, effect_155_rest_full);
SKILL_EFFECT(165, effect_165_def_spdef_window);
SKILL_EFFECT(185, effect_185_carry_status_on_kill);
SKILL_EFFECT(198, effect_198_random_drops);
SKILL_EFFECT(440, effect_440_pp_cost_window);
SKILL_EFFECT(599, effect_599_category_reduce);
SKILL_EFFECT(620, effect_620_crit_up_window);
SKILL_EFFECT(626, effect_626_random_boosts);
SKILL_EFFECT(660, effect_660_clear_and_heal);
SKILL_EFFECT(931, effect_931_drain_then_pp_zero);

 
SKILL_EFFECT(111, effect_111_level_scaled_extra);
SKILL_EFFECT(880, effect_880_break_rounds_priority_up);
SKILL_EFFECT(884, effect_884_seal_next_skill);
SKILL_EFFECT(1039, effect_1039_heal_window);
SKILL_EFFECT(788, effect_788_clear_then_anomaly_immune);
SKILL_EFFECT(606, effect_606_hp_compare_power);
SKILL_EFFECT(1176, effect_1176_chance_multiply);
SKILL_EFFECT(1010, effect_1010_clear_then_damage_up);
 
SKILL_EFFECT(864, effect_864_reflect_if_no_kill);
CARRY_EFFECT(807, carry_807_history);
SKILL_EFFECT(807, effect_807_fixed_from_foe_last);
SKILL_EFFECT(861, effect_861_pp_down_window);
 

 
SKILL_EFFECT(438, effect_438_chance_heal);
SKILL_EFFECT(765, effect_765_boost_ban);
SKILL_EFFECT(1500, effect_1500_combo_cap);
SKILL_EFFECT(1528, effect_1528_true_damage);
SKILL_EFFECT(1529, effect_1529_clear_then_true);
SKILL_EFFECT(1530, effect_1530_predator_true);
SKILL_EFFECT(1235, effect_1235_dodge_window);
 
SKILL_EFFECT(565, effect_565_first_heal);
SKILL_EFFECT(148, effect_148_second_drop);
SKILL_EFFECT(2145, effect_2145_transfer_anomalies);
SKILL_EFFECT(761, effect_761_heal_reduce);
 
 
SKILL_EFFECT(587, effect_587_defeat_punish);
SKILL_EFFECT(524, effect_524_defeat_fatigue);
SKILL_EFFECT(1140, effect_1140_attack_punish);
SKILL_EFFECT(877, effect_877_first_all_up);
SKILL_EFFECT(1207, effect_1207_double_drain);
SKILL_EFFECT(1171, effect_1171_reduce_if_no_kill);
SKILL_EFFECT(126, effect_126_atk_speed_window);
SKILL_EFFECT(187, effect_187_heal_window);
SKILL_EFFECT(502, effect_502_direct_cut_window);
SKILL_EFFECT(1154, effect_1154_extra_fixed_window);
SKILL_EFFECT(1351, effect_1351_hood_seal);
SKILL_EFFECT(1138, effect_1138_break_branch);
SKILL_EFFECT(871, effect_871_floor_window);
SKILL_EFFECT(540, effect_540_second_must_crit);
SKILL_EFFECT(723, effect_723_second_priority_down);
SKILL_EFFECT(834, effect_834_boost_lost_watch);
SKILL_EFFECT(1770, effect_1770_war_soul);
SKILL_EFFECT(1025, effect_1025_drain_heal);
SKILL_EFFECT(983, effect_983_register_probe);
SKILL_EFFECT(1099, effect_1099_clear_then_immune);
SKILL_EFFECT(799, effect_799_heal_percent);
SKILL_EFFECT(1568, effect_1568_ignore_shield);
SKILL_EFFECT(1113, effect_1113_clear_self_boosts);
SKILL_EFFECT(2144, effect_2144_switch_lock_both);
SKILL_EFFECT(1603, effect_1603_chance_pp_down);
SKILL_EFFECT(1463, effect_1463_dodge_death);
SKILL_EFFECT(2163, effect_2163_break_or_pp_zero);
SKILL_EFFECT(1711, effect_1711_clear_drops_anomaly);
SKILL_EFFECT(1868, effect_1868_switch_branch);

STATE_DISPLAY(77007610, "恢复效果降低百分比（方0施放）", "int")
STATE_DISPLAY(77007611, "恢复效果降低百分比（方1施放）", "int")
