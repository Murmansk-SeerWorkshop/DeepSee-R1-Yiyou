 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "use_window.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

namespace {

constexpr int kJiyuanPetId = 4797;
 
 
 
 
constexpr int kSuanliRestrictedKey = 2414 * 100 + 2;

 
 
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

 
 
 
 
EffectResult effect_867_tick_preempt_down(BattleContext* ctx, const EffectArgs& args) {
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

EffectResult effect_867_break_rounds_preempt_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int down = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
    ctx->rule_center_.grant_carrier(opp, 867, 1, ctx->roundCount + 1, EffectScope::ON_STAGE,
                                    ctx->round_effect_valid_id[opp]);
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 867,
                                 1, {opp, 0, down}, &effect_867_tick_preempt_down);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1012_drain_boosts_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    ctx->getPet(owner).shield_bank_.add( 0, amount,  1012,
                                         0);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1679_bleed_flush(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 7 || !g_core
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int target_slot = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int chance = args.int_args[4];
    const int arm_round = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    if (ctx->on_stage[opp] != target_slot) {
        return EffectResult::kOk;    
    }
    ElfPet& target = ctx->seerRobot[opp].elfPets[target_slot];
    if (target.hp <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const bool landed = roll_skill_percent(*ctx, 1679, 0, owner, opp, chance)
        && anomaly_triggered(g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), owner));
    if (!landed && g_core->drain_hp && args.int_args[6] > 0) {
        g_core->drain_hp(ctx, owner, opp, args.int_args[6]);
    }
    return EffectResult::kOk;
}

EffectResult effect_1679_after_action(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 7) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || args.int_args[6] != ctx->roundCount || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    const int dealt = ctx->ws.raw_attack_damage[owner];
    if (dealt <= args.int_args[2]) {
         
         
        if (g_core && g_core->drain_hp && args.int_args[5] > 0) {
            (void)g_core->drain_hp(ctx, owner, opp, args.int_args[5]);
        }
        return EffectResult::kOk;
    }
     
    const std::vector<int> payload{owner, opp, ctx->on_stage[opp],
                                   args.int_args[4], args.int_args[3], args.int_args[6], args.int_args[5]};
    Effect e(1679, 0, owner, -1, EffectArgs(payload), &effect_1679_bleed_flush);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OLD_ROUND_END_1, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 1679;
    ctx->register_skill_effect(State::BATTLE_OLD_ROUND_END_1, owner, std::move(ce));
    return EffectResult::kOk;
}

EffectResult effect_1679_threshold_bleed_or_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, args.int_args[1], args.int_args[2],
                                   args.int_args[3], args.int_args[4], args.int_args[5],
                                   ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1679, 0, owner, -1, EffectArgs(payload), &effect_1679_after_action);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 1679;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1814_after_action(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (roll_skill_percent(*ctx, 1814, 0, owner, opp, args.int_args[2]) && g_core->apply_anomaly) {
        landed = anomaly_triggered(
            g_core->apply_anomaly(ctx, opp, args.int_args[3], random_anomaly_duration(),
                                  owner));
    }
    if (!landed && g_core->drain_hp && args.int_args[4] > 0) {
        (void)g_core->drain_hp(ctx, owner, opp, args.int_args[4]);
    }
    return EffectResult::kOk;
}

EffectResult effect_1814_submission_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, args.int_args[1], args.int_args[3],
                                   args.int_args[4], args.int_args[5]};
    register_window_from_now(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1814, rounds,
                          payload, &effect_1814_after_action);
    register_window_from_now(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1814, rounds,
                          payload, &effect_1814_after_action);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2245_shield_hood_per_dead(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield = args.int_args[2];
    const int hood = args.int_args[3];
    if (owner < 0 || owner > 1 || shield <= 0 || hood <= 0) {
        return EffectResult::kOk;
    }
    int dead = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->is_vanished(owner, slot)) {
            continue;
        }
        if (ctx->seerRobot[owner].elfPets[slot].hp <= 0) {
            ++dead;
        }
    }
    if (dead <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    self.shield_bank_.add( 0, shield * dead,  2245,  0);
    self.hood_bank_.add( 0, hood * dead,  2245,  0);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2303_full_hp_branch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int cost_denom = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int drain_denom = args.int_args[4];
    const int pp_down = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || cost_denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp >= max_hp_of(ctx, owner)) {
         
        g_core->deal_pink_damage(ctx, owner, max_hp_of(ctx, owner) / cost_denom,
                                 DamageKind::PERCENT_VALUE, owner);
        if (g_core->apply_anomaly && anomaly > 0) {
            (void)g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), owner);
        }
        return EffectResult::kOk;
    }
     
    if (g_core->drain_hp && drain_denom > 0) {
        (void)g_core->drain_hp(ctx, owner, opp, drain_denom);
    }
    if (g_core->pp_reduce && pp_down > 0) {
        (void)g_core->pp_reduce(ctx, opp, pp_down);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2321_after_action(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || args.int_args[4] != ctx->roundCount || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (ctx->ws.raw_attack_damage[owner] >= args.int_args[2]) {
        return EffectResult::kOk;    
    }
    if (ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].hp <= 0) {
        return EffectResult::kOk;
    }
    foe_bound::in_rounds(ctx, owner, 2321, SealKind::SEAL_ATTRIBUTE, args.int_args[3], true);
    return EffectResult::kOk;
}

EffectResult effect_2321_low_damage_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, args.int_args[1], args.int_args[2],
                                   args.int_args[3], ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2321, 0, owner, -1, EffectArgs(payload), &effect_2321_after_action);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 2321;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2322_dispel_self_nullify_if_restricted(BattleContext* ctx,
                                                           const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    if (g_core->dispel_active_anomalies) {
        (void)g_core->dispel_active_anomalies(ctx, owner);
    }
     
    const ElfPet& self = ctx->getPet(owner);
    const auto it = self.on_stage_storage.find(kSuanliRestrictedKey);
    if (it != self.on_stage_storage.end()) {
         
         
         
        bool restricted = false;
        if (const bool* v = std::any_cast<bool>(&it->second)) {
            restricted = *v;
        } else if (const int* v = std::any_cast<int>(&it->second)) {
            restricted = *v != 0;
        }
        if (restricted) {
            ctx->ws.hit_invalid_zero_damage[owner] = true;
        }
    }
    return EffectResult::kOk;
}

 
SKILL_EFFECT(867, effect_867_break_rounds_preempt_down);
SKILL_EFFECT(1012, effect_1012_drain_boosts_shield);
SKILL_EFFECT(1679, effect_1679_threshold_bleed_or_drain);
SKILL_EFFECT(1814, effect_1814_submission_window);
SKILL_EFFECT(2245, effect_2245_shield_hood_per_dead);
SKILL_EFFECT(2303, effect_2303_full_hp_branch);
SKILL_EFFECT(2321, effect_2321_low_damage_seal);
SKILL_EFFECT(2322, effect_2322_dispel_self_nullify_if_restricted);

}   
