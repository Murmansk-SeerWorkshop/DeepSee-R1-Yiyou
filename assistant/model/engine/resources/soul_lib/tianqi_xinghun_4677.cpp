 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "../tianqi_runtime.h"

namespace {

 
 
 
constexpr int kTianqiMarkId = 2272;
constexpr int kFifthSkillId = 28810;    
constexpr int kStarBlessing = static_cast<int>(AbnormalStatusId::StarBlessing);    
constexpr int kStarWisdom = static_cast<int>(AbnormalStatusId::StarWisdom);        
constexpr int kFatigue = static_cast<int>(AbnormalStatusId::Fatigue);              
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);                    
constexpr int kMysteryCycleElement = 123;   
constexpr int kFullDial = 12;
constexpr int kCoverageAll = -1;            

int host_slot(BattleContext* ctx, int side) {
    const int slot = ctx->find_pet_with_soulmark(side, kTianqiMarkId);
    return slot;
}

 
 
void star_awaken(BattleContext* ctx, int side, int rounds) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    const int slot = ctx->on_stage[side];
    ElfPet& host = ctx->seerRobot[side].elfPets[slot];
    if (host.soulMark.id != kTianqiMarkId || host.hp <= 0) {
        return;
    }
     
    if (g_core && g_core->dispel_active_anomalies) {
        g_core->dispel_active_anomalies(ctx, side);
    }
     
    const int atk = host.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK];
    const int spatk = host.numericalProperties[NumericalPropertyIndex::SPECIAL_ATTACK];
     
    if (atk != spatk && g_core && g_core->apply_anomaly_raw) {
        g_core->apply_anomaly_raw(ctx, side, atk > spatk ? kStarBlessing : kStarWisdom, rounds, side);
    }
     
}

 
void grant_star_conditional_immunity(BattleContext* ctx, int side) {
    auto cond = [side](const BattleContext* c, int status_id) -> bool {
        if (!c || side < 0 || side > 1 || !g_core || !g_core->has_active_anomaly) {
            return false;
        }
        const bool ci = g_core->has_active_anomaly(const_cast<BattleContext*>(c), side, kStarBlessing);
        const bool zhe = g_core->has_active_anomaly(const_cast<BattleContext*>(c), side, kStarWisdom);
        if (status_id == kFatigue) {
            return ci;                        
        }
        if (status_id == kFear) {
            return zhe;                       
        }
        if (is_control_abnormal_status(static_cast<AbnormalStatusId>(status_id))) {
            return ci && zhe;                 
        }
        return false;
    };
     
    ctx->rule_center_.grant_immune(side, static_cast<int>(ImmunityType::ANOMALY),
                                   kCoverageAll,  0,
                                    0, ctx->roundCount,  0,
                                    false, EffectScope::ON_STAGE,  -1,
                                    0,  kTianqiMarkId,
                                   static_cast<int>(ImmunityTier::Modern), std::move(cond));
}

 
 
 
 
 
void sync_attack_immunity(BattleContext* ctx, int side, TianqiRuntime& state) {
    const bool active = state.returning || state.dial >= kFullDial;
    if (active) {
         
        state.atk_immune_handle = g_core
            ? g_core->seal_skill(ctx,  side,  1 - side,
                                  kTianqiMarkId,  false,
                                  true,  0,  1,
                                  true,  -1,
                                 EffectScope::ON_STAGE,  false,
                                  100,  false)
            : 0;
    } else if (state.atk_immune_handle != 0) {
        ctx->rule_center_.revoke(state.atk_immune_handle);
        state.atk_immune_handle = 0;
    }
}

 
void zero_random_pp(BattleContext* ctx, int actor, int victim) {
    ElfPet& pet = ctx->seerRobot[victim].elfPets[ctx->on_stage[victim]];
    std::vector<ChanceOption> candidates;
    for (std::size_t i = 0; i < pet.skills.size(); ++i) {
        if (pet.skills[i].pp > 0) {
            candidates.push_back({static_cast<int>(i), 1});
        }
    }
    if (candidates.empty()) {
        return;
    }
    const int slot = choose_soul_slot(*ctx, kTianqiMarkId, 0, actor, victim, candidates);
    (void)g_core->pp_zero_slot(ctx, victim, slot, actor);
}

 
void on_anomaly_expired(BattleContext* ctx, int side, const BattleEvent& ev) {
    if (ev.target != side || !onstage_has_soul_mark(ctx, side, kTianqiMarkId)) {
        return;
    }
    TianqiRuntime& state = tianqi_rt(ctx->plugin_storage, side);
    if (state.dial >= kFullDial || state.returning) {
        return;    
    }
    if (state.last_turn_round == ctx->roundCount) {
        return;    
    }
    state.last_turn_round = ctx->roundCount;
    ++state.dial;
    tianqi_publish(ctx->plugin_storage, side, state.dial, state.returning);
     
    state.shield_round = ctx->roundCount + 1;
    if (state.dial >= kFullDial) {
        state.returning = true;    
    }
    tianqi_publish(ctx->plugin_storage, side, state.dial, state.returning);
    sync_attack_immunity(ctx, side, state);
}

 
 
constexpr int kPendingAwaken = 2272001;
EffectResult finish_star_entry(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side >= 0 && side < 2 && ctx->getPet(side).on_stage_storage.erase(kPendingAwaken))
        star_awaken(ctx, side, 2);
    return EffectResult::kOk;
}

EffectResult tianqi_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    TianqiRuntime& state = tianqi_rt(ctx->plugin_storage, side);
    if (ctx->currentState == State::OPERATION_CHOOSE_SKILL_MEDICAMENT)
        ctx->getPet(side).on_stage_storage[kPendingAwaken] = true;
    else
        star_awaken(ctx, side, 2);
    grant_star_conditional_immunity(ctx, side);
    sync_attack_immunity(ctx, side, state);

    tianqi_publish(ctx->plugin_storage, side, state.dial, state.returning);
     
    if (state.watcher_id == 0) {
        state.watcher_id = ctx->event_center_.register_watcher(
            EventType::EVENT_ANOMALY_EXPIRED, side, ctx->roundCount,
             0,  false,
            [side](BattleContext* c, const BattleEvent& ev) {
                on_anomaly_expired(c, side, ev);
            },
            WatcherScope::TEAM);
    }

     
     
    if (!state.pink_registered) {
        state.pink_registered = true;
        ctx->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA, side,
            [side](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != side || c->resolvedPink.target != side
                    || !onstage_has_soul_mark(c, side, kTianqiMarkId)) {
                    return;
                }
                if (tianqi_rt(c->plugin_storage, side).shield_round != c->roundCount || c->resolvedPink.final <= 0) {
                    return;
                }
                c->resolvedPink.final /= 100;
            },
            EffectScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult tianqi_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    TianqiRuntime& state = tianqi_rt(ctx->plugin_storage, side);
     
    ctx->ws.sum_attack_values[side] = onstage_has_soul_mark(ctx, side, kTianqiMarkId);
     
    if (state.shield_round == ctx->roundCount && ctx->on_stage[side] == host_slot(ctx, side)) {
        ctx->ws.damage_reduce_mul[side][3] = 99;
    }
     
     
    if ((state.returning || state.dial >= kFullDial)
        && ctx->on_stage[side] == host_slot(ctx, side)) {
        ctx->declare_extra_action(side);
        sync_attack_immunity(ctx, side, state);
    }
    return EffectResult::kOk;
}

 
EffectResult tianqi_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || ctx->roundChoice[side][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[side][1];
    ElfPet& host = ctx->getPet(side);
    if (idx < 0 || idx >= static_cast<int>(host.skills.size())) {
        return EffectResult::kOk;
    }
    const Skills& chosen = host.skills[static_cast<std::size_t>(idx)];
     
     
     
    SkillType effective = chosen.type;
    if (chosen.id == kFifthSkillId && g_core && g_core->has_active_anomaly) {
        const bool ci = g_core->has_active_anomaly(ctx, side, kStarBlessing);
        const bool zhe = g_core->has_active_anomaly(ctx, side, kStarWisdom);
        if (ci && !zhe) {
            effective = SkillType::Physical;
        } else if (zhe && !ci) {
            effective = SkillType::Special;
        }
    }
    if (effective == SkillType::Special) {
        ctx->ws.preemptive_level[side] += 1;
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult tianqi_physical_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
     
    if (!ctx->ws.skill_resolution_ready[side]
        || ctx->ws.skill_type_view[side] != static_cast<int>(SkillType::Physical)) {
        return EffectResult::kOk;
    }
    const int target = 1 - side;
    ElfPet& opp = ctx->getPet(target);
     
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int defenses = opp.numericalBase[NumericalPropertyIndex::DEFENSE]
                       + opp.numericalBase[NumericalPropertyIndex::SPECIAL_DEFENSE];
    const int amount = static_cast<int>(static_cast<int64_t>(defenses) * 30 / 100);
     
    (void)absorb_hp::take(ctx, side, target, amount, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

 
 
EffectResult tianqi_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) return EffectResult::kOk;
    const int side = resolve_owner_from_args(ctx, args);
    if (!onstage_has_soul_mark(ctx, side, kTianqiMarkId)) return EffectResult::kOk;
    auto& state = tianqi_rt(ctx->plugin_storage, side);
    if (state.shield_round == ctx->roundCount) {
        state.re_star_at = ctx->roundCount;
        zero_random_pp(ctx, side, 1 - side);
    }
    return EffectResult::kOk;
}

 
EffectResult tianqi_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) return EffectResult::kOk;
    const int side = resolve_owner_from_args(ctx, args);
    if (!onstage_has_soul_mark(ctx, side, kTianqiMarkId)) return EffectResult::kOk;
    auto& state = tianqi_rt(ctx->plugin_storage, side);
    if (state.re_star_at == ctx->roundCount) {
        state.re_star_at = -1;
         
        star_awaken(ctx, side, 2 + 1);
    }
    return EffectResult::kOk;
}

 
 
void fuzhou_extra(BattleContext* ctx, int side) {
    TianqiRuntime& state = tianqi_rt(ctx->plugin_storage, side);
    if (!state.returning && state.dial < kFullDial) {
        return;
    }
    if (g_core && g_core->deal_attribute_damage) {
        const int element[2] = {kMysteryCycleElement, 0};
        g_core->deal_attribute_damage(ctx, 1 - side,  120, element, side);
    }
    if (state.dial > 0) {
        --state.dial;    
    }
    if (state.dial == 0) {
        state.returning = false;    
    }
    tianqi_publish(ctx->plugin_storage, side, state.dial, state.returning);
    sync_attack_immunity(ctx, side, state);
}

EffectResult tianqi_extra_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    fuzhou_extra(ctx, side);
    return EffectResult::kOk;
}

EffectResult tianqi_extra_second(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    fuzhou_extra(ctx, side);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kTianqiMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &tianqi_enter,
                               false,  true, SoulScope::STAGE),
              SoulMarkNodeRef(State::OPERATION_ENTER_STAGE, &finish_star_entry,
                              false, false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &tianqi_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &tianqi_move_right,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &tianqi_physical_drain,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &tianqi_physical_drain,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, &tianqi_round_tick,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &tianqi_round_end,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_EXTRA_ACTION, &tianqi_extra_first,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_EXTRA_ACTION, &tianqi_extra_second,
                               false,  false, SoulScope::STAGE)});
