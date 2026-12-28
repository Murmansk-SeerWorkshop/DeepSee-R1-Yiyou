#include <primitives/heal_scaling.h>
#include <effects/next_anomaly_conversion.h>
#include <effects/ade_c1f66584_anomaly.h>
#include <primitives/ade_fa7053b3_skill_heal.h>
 










#include <cstdint>
#include <primitives/battle_primitives.h>
#include <primitives/absorb_hp.h>

#include <abnormal-system/abnormal-types.h>
#include <effects/continuousEffect.h>
#include <entities/elf-pet.h>
#include <entities/mark.h>
#include <fsm/battleContext.h>
#include <fsm/state.h>
#include <effects/damage_pipeline.h>           
#include <numerical-calculation/calculation.h>    

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

 
 
 
 
 
 
 
void emit_anomaly_events(BattleContext* ctx, int target, int anomaly_id, int actor) {
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_ANOMALY_APPLIED, actor, target,
                                        anomaly_id});
    if (is_control_abnormal_status(static_cast<AbnormalStatusId>(anomaly_id))) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_CONTROLLED, actor, target});
    }
}

 
 
 
 
 
 
 
void emit_hp_exhausted(BattleContext* ctx, int actor, int target, DamageKind kind) {
    if (!ctx || target < 0 || target > 1) {
        return;
    }
    if (ctx->seerRobot[target].elfPets[ctx->on_stage[target]].hp > 0) {
        return;    
    }
    BattleEvent ev{EventType::EVENT_HP_EXHAUSTED, actor, target,
                   0, static_cast<int>(ctx->currentState)};
    ev.damage_kind = static_cast<int>(kind);
    ctx->event_center_.emit(ev);
     
     
     
     
     
    ctx->event_center_.drain(ctx, ctx->roundCount);
}

 
 
 
void mark_first_exhaust_flag(BattleContext* ctx, int actor, int target) {
    if (!ctx || ctx->ws.first_to_exhaust_foe >= 0 || actor < 0 || actor > 1
        || actor == target || target < 0 || target > 1) {
        return;
    }
    ctx->ws.first_to_exhaust_foe = actor;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void write_ability_level(BattleContext* ctx, int target, int stat, int new_level) {
    const int delta = new_level - ctx->ability_levels[target][stat];
    if (delta == 0) {
         
         
         
        return;
    }
    ctx->ability_levels[target][stat] = new_level;
    int& view = ctx->ws.view_levels[target][stat];
    if (ctx->ws.hit_levels_set) {    
        if (view != ctx->ws.hit_levels_after[target][stat]) ctx->ws.hit_levels[target][stat] = view;
        ctx->ws.hit_levels_after[target][stat] = new_level;
    }
    view = new_level;
    BattleEvent ev{EventType::EVENT_STAT_CHANGED,  -1, target, 0};
    ev.state = static_cast<int>(ctx->currentState);
    ev.stat_index = stat;
    ev.level_after = new_level;
    ev.level_delta = delta;
    ctx->event_center_.emit(ev);
}

}  

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
static int resolve_anomaly_conversion(BattleContext* ctx, int target, int incoming) {
    const auto& conv = ctx->anomaly_conversion[target];
    const auto it = conv.find(incoming);
    return it != conv.end() ? it->second : incoming;
}

 
static int roll_anomaly_duration(BattleContext* ctx, int anomaly_id, int actor, int target) {
    if (ctx->anomaly_duration_cap[target] == 2) return 2;    
    return ctx->choose_legacy_range(2, 3,
        engine_chance(EngineChanceRule::AnomalyDuration, anomaly_id, actor, target),
        ChanceSingleton::ConsumeDraw);
}

 
 
 
static ApplyAnomalyResult apply_anomaly_impl(BattleContext* ctx,
                                             int target,
                                             int anomaly_id,
                                             int duration_rounds,
                                             int actor,
                                             int reflect_depth,
                                             AnomalyChannel channel,
                                             int chance_pct,
                                             ChanceSource source, bool pooled = false) {
     
     
    const int tier_filter =
        (channel == AnomalyChannel::Ancient)
            ? static_cast<int>(ImmunityTier::Ancient) : -1;
    const bool check_defense = (channel != AnomalyChannel::Raw);
     
    if (target < 0 || target > 1) {
        return ApplyAnomalyResult::INVALID_PARAM;
    }
    if (!is_valid_abnormal_status_id(anomaly_id)) {
        return ApplyAnomalyResult::INVALID_PARAM;
    }

    ElfPet& pet = ctx->getPet(target);

     
    if (pet.hp <= 0) {
        return ApplyAnomalyResult::TARGET_DEFEATED;
    }

     
     
     
     
     
     
     
     
     
    if (channel == AnomalyChannel::Modern && reflect_depth == 0 && actor >= 0 && actor <= 1
        && ctx->rule_center_.has_attach_ban(actor, RuleCenter::kAttachBanAnomaly,
                                            state_coverage_bit(ctx->currentState),
                                            ctx->roundCount)) {
        return ApplyAnomalyResult::BLOCKED_BY_EFFECT;
    }

     
     
     
     
     
     
     
     
     
     
     
    if (channel == AnomalyChannel::Modern && reflect_depth == 0 && actor >= 0 && actor <= 1 && actor != target
        && anomaly_id != static_cast<int>(AbnormalStatusId::Resolution)) {
        ctx->ws.anomaly_applied_by_opponent[target] = true;
    }

     
     
    if (anomaly_id == static_cast<int>(AbnormalStatusId::Curse)
        && actor == 1 - target && reflect_depth == 0 && channel == AnomalyChannel::Modern
        && ctx->plugin_storage.count(2559000 + actor)) {
        auto& memory = ctx->getPet(actor).soulmark_storage;
        chance_pct = memory.emplace(255901, true).second ? 100 : 0;
    }

     
     
    auto report_attempt = [&](int pct) {
        if (!pooled && reflect_depth == 0 && actor == 1-target && pct > 0 &&
            ctx->event_center_.has_watchers(EventType::EVENT_ANOMALY_ATTEMPT))
            ctx->event_center_.emit({EventType::EVENT_ANOMALY_ATTEMPT,actor,target,std::min(100,pct)});
    };
    if (chance_pct < 0) report_attempt(100);

     
     
     
     
     
     
     
     
     
     
     
     
     
    if (chance_pct >= 0) {
        const int final_pct = ctx->rule_center_.rewrite_anomaly_chance(
            target, actor, chance_pct, ChanceTag::AnomalyAttach, source, ctx->roundCount);
         
         
         
         
         
         
        report_attempt(final_pct);
        if (final_pct < 100) {
            BattleEvent low{final_pct <= 50 ? EventType::EVENT_ANOMALY_ATTACH_LOW_CHANCE
                            : EventType::EVENT_ANOMALY_ATTACH_MID_CHANCE, actor, target,
                            final_pct, static_cast<int>(ctx->currentState)};
            low.chance_source = static_cast<int>(source);
            ctx->event_center_.emit(low);
        }
        if (final_pct <= 0) {
            return ApplyAnomalyResult::ROLL_FAILED;
        }
        if (final_pct < 100
            && !ctx->roll_legacy_gate(final_pct, 100,
                                      engine_chance(EngineChanceRule::AnomalyApplication,
                                                    anomaly_id, actor, target),
                                      ChanceSingleton::SkipDraw)) {
            return ApplyAnomalyResult::ROLL_FAILED;
        }
    }

     
     
     
     
     
     
     
     
     
     
     
    if (check_defense && channel == AnomalyChannel::Modern
        && ade_c1f66584::anomaly_effect(ctx, target, static_cast<int>(AbnormalStatusId::Stasis))
        && is_control_abnormal_status(static_cast<AbnormalStatusId>(anomaly_id))) {
        return ApplyAnomalyResult::TARGET_IMMUNE;
    }

     
    const bool can_reflect = channel == AnomalyChannel::Modern && reflect_depth == 0
        && actor >= 0 && actor <= 1 && actor != target;
    const auto reflect_to_actor = [&](std::size_t reflections) {
        for (std::size_t i = 0; i < reflections; ++i) {
            apply_anomaly_impl(ctx, actor, anomaly_id, duration_rounds,
                                target,  1,
                                AnomalyChannel::Modern,
                                -1,    
                               source);
        }
    };
    const auto emit_immuned = [&]() {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_ANOMALY_IMMUNED, actor, target,
                                            anomaly_id, static_cast<int>(ctx->currentState)});
    };

     
     
     
     
     
     
     
    const bool attach_pierced = (channel == AnomalyChannel::Modern
        && actor >= 0 && actor <= 1
        && ctx->rule_center_.has_attach_pierce(ctx, actor, kPierceAnomaly, ctx->roundCount));

     
     
     
    if (check_defense) {
        RuleCenter::AnomalyProtection protection;
        if (reflect_depth == 0) {
            protection = ctx->rule_center_.resolve_anomaly_protection(
                target, state_coverage_bit(ctx->currentState), ctx->roundCount, anomaly_id,
                tier_filter, ctx, attach_pierced, can_reflect);
        } else if (!attach_pierced) {
             
            protection.blocked = ctx->resolve_immunity(
                target, ImmunityType::ANOMALY, ctx->currentState, anomaly_id,  0, tier_filter);
        }
        if (protection.blocked) emit_immuned();
        reflect_to_actor(protection.reflections);
        if (protection.blocked) {
            return protection.reflections > 0 ? ApplyAnomalyResult::REFLECTED
                                             : ApplyAnomalyResult::TARGET_IMMUNE;
        }
    }

     
     
     
    if (check_defense && !attach_pierced
        && (ctx->resolve_immunity(target, ImmunityType::ANOMALY, ctx->currentState, anomaly_id,
                                   1, tier_filter)
            || has_mark(pet.marks, 0))) {
        emit_immuned();
        return ApplyAnomalyResult::TARGET_IMMUNE;
    }

     
     
     
     
     
     
     
     
     
     
    int effective_resistance = 0;
    if (channel == AnomalyChannel::Modern && reflect_depth == 0 && !attach_pierced
        && !is_subsidiary_abnormal_status(static_cast<AbnormalStatusId>(anomaly_id))
        && pet.resistance.isResistantTo(
               anomaly_id,
               [&](int id, ResistanceSystem::Trial trial, int percent) {
                   effective_resistance = percent;
                   const int subsite = id * 2 + static_cast<int>(trial);
                   return ctx->roll_legacy_gate(percent, 100,
                                                engine_chance(EngineChanceRule::AnomalyResistance,
                                                              subsite, actor, target),
                                                ChanceSingleton::ConsumeDraw);
               },
               ctx->on_stage[target] >= 0 && ctx->on_stage[target] < 6
                   ? ctx->anomaly_resist_low_penalty[target][ctx->on_stage[target]]
                   : 0)) {
        const int resolved = resolve_anomaly_conversion(
            ctx, target, static_cast<int>(AbnormalStatusId::AbnormalImmunity));
         
         
        const bool after_tick = ctx->currentState > State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS
                             && ctx->currentState < State::BATTLE_ROUND_COMPLETION;
        ctx->set_abnormal_status_end_round(target, resolved, ctx->roundCount + 2 + int(after_tick));
        emit_anomaly_events(ctx, target, resolved, actor);
         
         
        if (ctx->event_center_.has_watchers(EventType::EVENT_RESISTANCE_TRIGGERED))
            ctx->event_center_.emit({EventType::EVENT_RESISTANCE_TRIGGERED, actor, target, effective_resistance});
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_ANOMALY_RESISTED, actor, target,
                                            anomaly_id, static_cast<int>(ctx->currentState)});
        return ApplyAnomalyResult::RESISTED_BY_RESISTANCE;
    }

     
     
    const int resolved = (channel == AnomalyChannel::Modern)
                             ? next_anomaly::consume(pet, anomaly_id, duration_rounds,
                                   resolve_anomaly_conversion(ctx, target, anomaly_id))
                             : anomaly_id;
    const bool converted = (channel == AnomalyChannel::Modern && resolved != anomaly_id);

     
     
     
    const auto emit_converted = [&]() {
        if (!converted) {
            return;
        }
        BattleEvent ev{EventType::EVENT_ANOMALY_CONVERTED, actor, target, anomaly_id,
                       static_cast<int>(ctx->currentState)};
        ev.converted_to = resolved;
        ctx->event_center_.emit(ev);
    };

     
    if (duration_rounds <= 0) {
        duration_rounds = roll_anomaly_duration(ctx, resolved, actor, target);
    }
     
     
    if (ctx->anomaly_duration_cap[target] > 0) {
        duration_rounds = std::min(duration_rounds, ctx->anomaly_duration_cap[target]);
    }

     
     
     
    const bool replacement = ctx->currentState == State::CHOOSE_AFTER_DEATH ||
        (source == ChanceSource::SoulMark &&
         ctx->currentState == State::BATTLE_AFTER_DEFEATING_OPPONENT &&
         !ctx->event_center_.quiescent());
    const int end_round = ctx->roundCount + duration_rounds
                        + int(ctx->currentState == State::BATTLE_OPPONENT_DEFEAT_STATUS || replacement);
     
     
    bool already_has_same = ctx->has_active_abnormal_status(target, resolved);
    if (already_has_same) {
        const bool longer = end_round > ctx->get_abnormal_status_end_round(target, resolved);
        ctx->set_abnormal_status_end_round(target, resolved, end_round);
        emit_anomaly_events(ctx, target, resolved, actor);
        emit_converted();
        return converted ? ApplyAnomalyResult::CONVERTED
             : longer    ? ApplyAnomalyResult::DURATION_EXTENDED
                         : ApplyAnomalyResult::SUCCESS;
    }

     
     
    ctx->set_abnormal_status_end_round(target, resolved, end_round);
     
     
     
     
     
     
     
     
     
     
     
     
    if (resolved == static_cast<int>(AbnormalStatusId::Fanaticism)
        && actor >= 0 && actor <= 1 && actor != target) {
        if (ctx->faith_target(target).side < 0) {
            ctx->set_faith_target(target, actor, ctx->on_stage[actor]);
        }
    }
     
    emit_anomaly_events(ctx, target, resolved, actor);
    emit_converted();

#ifdef BATTLE_FSM_VERBOSE_DEFAULT
    std::cout << "[apply_anomaly] target=" << target
              << " anomaly=" << abnormal_status_name_cn(resolved)
              << "(" << resolved << ")"
              << " duration=" << duration_rounds
              << " end_round=" << end_round
              << (converted ? " [converted]" : "")
              << std::endl;
#endif

    return converted ? ApplyAnomalyResult::CONVERTED : ApplyAnomalyResult::SUCCESS;
}

 
ApplyAnomalyResult apply_anomaly(BattleContext* ctx,
                                 int target,
                                 int anomaly_id,
                                 int duration_rounds,
                                 int actor,
                                 int chance_pct,
                                 ChanceSource source) {
    return apply_anomaly_impl(ctx, target, anomaly_id, duration_rounds, actor,
                               0,  AnomalyChannel::Modern,
                              chance_pct, source);
}

 
ApplyAnomalyResult apply_anomaly_ancient(BattleContext* ctx,
                                         int target,
                                         int anomaly_id,
                                         int duration_rounds,
                                         int actor,
                                         int chance_pct,
                                         ChanceSource source) {
    return apply_anomaly_impl(ctx, target, anomaly_id, duration_rounds, actor,
                               0,  AnomalyChannel::Ancient,
                              chance_pct, source);
}

 
ApplyAnomalyResult apply_anomaly_raw(BattleContext* ctx,
                                     int target,
                                     int anomaly_id,
                                     int duration_rounds,
                                     int actor,
                                     int chance_pct,
                                     ChanceSource source) {
    return apply_anomaly_impl(ctx, target, anomaly_id, duration_rounds, actor,
                               0,  AnomalyChannel::Raw,
                              chance_pct, source);
}

 
 
 
 

RandomAnomalyResult attach_random_anomalies(BattleContext* ctx,
                                            int target,
                                            const std::vector<int>& base_pool,
                                            int count,
                                            int probability_pct,
                                            int actor,
                                            ChanceSource source) {
    RandomAnomalyResult out;
    if (!ctx || target < 0 || target > 1 || count <= 0 || probability_pct <= 0
        || base_pool.empty()) {
        return out;
    }
     
    auto pool = ctx->rule_center_.resolve_anomaly_pool(ctx, base_pool);
     
    if (actor >= 0 && actor < 2 && ctx->plugin_storage.contains(990125610 + actor)
        && std::ranges::find(pool, static_cast<int>(AbnormalStatusId::Curse)) != pool.end()) {
        pool = {static_cast<int>(AbnormalStatusId::Curse),
                static_cast<int>(AbnormalStatusId::FlameCurse),
                static_cast<int>(AbnormalStatusId::DeathCurse),
                static_cast<int>(AbnormalStatusId::WeaknessCurse)};
        if (count < static_cast<int>(pool.size())) ++count;
    }
    if (pool.empty()) {
        return out;
    }
    out.requested = std::min(count, static_cast<int>(pool.size()));
     
     
     
     
    const int gated_pct = ctx->rule_center_.rewrite_anomaly_chance(
        target, actor, probability_pct, ChanceTag::AnomalyAttach, source, ctx->roundCount);
     
     
     
    if (actor == 1-target && gated_pct > 0 && ctx->event_center_.has_watchers(EventType::EVENT_ANOMALY_ATTEMPT))
        ctx->event_center_.emit({EventType::EVENT_ANOMALY_ATTEMPT,actor,target,std::min(100,gated_pct)});
    if (gated_pct < 100) {
        BattleEvent low{gated_pct <= 50 ? EventType::EVENT_ANOMALY_ATTACH_LOW_CHANCE
                            : EventType::EVENT_ANOMALY_ATTACH_MID_CHANCE, actor, target,
                        gated_pct, static_cast<int>(ctx->currentState)};
        low.chance_source = static_cast<int>(source);
        ctx->event_center_.emit(low);
    }
    if (gated_pct < 100
        && (gated_pct <= 0
            || !ctx->roll_legacy_gate(gated_pct, 100,
                                      engine_chance(EngineChanceRule::RandomAnomaly, 0, actor, target),
                                      ChanceSingleton::SkipDraw))) {
        return out;
    }
    out.rolled = 1;
     
    std::vector<int> bag = pool;
    std::vector<ChanceOption> options;
    options.reserve(bag.size());
    for (int pick = 0; pick < out.requested; ++pick) {
        const auto first = bag.begin() + pick;
        options.clear();
        for (auto it = first; it != bag.end(); ++it) {
            options.push_back({*it, 1});
        }
        const int selected = ctx->choose_legacy_slot(options,
            engine_chance(EngineChanceRule::RandomAnomaly, 1, actor, target),
            ChanceSingleton::ConsumeDraw);
        std::iter_swap(first, std::find(first, bag.end(), selected));
        const ApplyAnomalyResult r = apply_anomaly_impl(ctx, target, bag[pick], -1, actor,
            0, AnomalyChannel::Modern, -1, source,  true);
        if (r == ApplyAnomalyResult::SUCCESS || r == ApplyAnomalyResult::REPLACED_EXISTING
            || r == ApplyAnomalyResult::DURATION_EXTENDED
            || r == ApplyAnomalyResult::CONVERTED) {
            ++out.landed;
        }
    }
    return out;
}

 
 
 

namespace {

 
int anomaly_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
 
 
 
 
 
void deal_anomaly_damage(BattleContext* ctx, int target, const ElfPet& pet,
                         const AbnormalDamageProfile& profile, int actor) {
    int amount = profile.numerator;
    if (profile.denominator > 0) {
        const int max_hp = anomaly_max_hp(pet);
        if (max_hp <= 0) {
            return;
        }
        amount = std::max(1, max_hp * profile.numerator / profile.denominator);
    }
    if (amount <= 0) {
        return;
    }
    DamageKind kind = DamageKind::FIXED;
    switch (profile.tier) {
        case AbnormalDamageTier::TruePercent: kind = DamageKind::TRUE_DMG; break;
        case AbnormalDamageTier::Percent:     kind = DamageKind::PERCENT_VALUE; break;
        case AbnormalDamageTier::Fixed:       kind = DamageKind::FIXED; break;
        case AbnormalDamageTier::None:        return;
    }
    const int hp_before = pet.hp;
    deal_damage(ctx, target, amount, kind, actor);
     
    if (profile.heal_opponent_equal && actor >= 0 && actor != target) {
        const ElfPet& pet_after = ctx->getPet(target);
        const int actual = hp_before - pet_after.hp;
        if (actual > 0) {
            heal_amount(ctx, actor, actual);
        }
    }
}

 
 
 
 
void derive_anomaly(BattleContext* ctx, int target, const ElfPet&  ,
                    int source_id, int actor) {
    const AbnormalDerivation d = abnormal_derivation(static_cast<AbnormalStatusId>(source_id));
    if (d.group == AbnormalDerivationGroup::None) {
        return;
    }

    int derived_id = d.derived_id;
    if (d.group == AbnormalDerivationGroup::CurseRoll) {
         
        static constexpr ChanceOption kCurseRoll[] = {
            {static_cast<int>(AbnormalStatusId::FlameCurse), 1},
            {static_cast<int>(AbnormalStatusId::DeathCurse), 1},
            {static_cast<int>(AbnormalStatusId::WeaknessCurse), 1},
        };
        derived_id = ctx->choose_legacy_slot(kCurseRoll,
            engine_chance(EngineChanceRule::DerivedAnomaly, source_id * 2, actor, target),
            ChanceSingleton::ConsumeDraw);
    }
    if (!is_valid_abnormal_status_id(derived_id)) {
        return;
    }

    int rounds;
    if (d.derived_rounds_min <= 0) {
        rounds = roll_anomaly_duration(ctx, derived_id, actor, target);
    } else {
        const int hi = std::max(d.derived_rounds_min, d.derived_rounds_max);
        rounds = ctx->choose_legacy_range(d.derived_rounds_min, hi,
            engine_chance(EngineChanceRule::DerivedAnomaly, source_id * 2 + 1, actor, target),
            ChanceSingleton::ConsumeDraw);
    }
     
     
     
     
     
     
     
    const int new_end = ctx->roundCount + rounds + 1;
     
     
    const int existing_end = ctx->get_abnormal_status_end_round(target, derived_id);
    if (!ctx->has_active_abnormal_status(target, derived_id) || existing_end < new_end) {
        ctx->set_abnormal_status_end_round(target, derived_id, new_end);
    }
    emit_anomaly_events(ctx, target, derived_id, actor);

     
    for (int i = 0; i < 2; ++i) {
        if (d.stat_indices[i] < 0 || d.stat_deltas[i] == 0) {
            continue;
        }
        stat_drop_piercing(ctx, target, d.stat_indices[i], -d.stat_deltas[i]);
    }

#ifdef BATTLE_FSM_VERBOSE_DEFAULT
    std::cout << "[derive_anomaly] target=" << target
              << " " << abnormal_status_name_cn(source_id) << "(" << source_id << ")"
              << " -> " << abnormal_status_name_cn(derived_id) << "(" << derived_id << ")"
              << " rounds=" << rounds << std::endl;
#endif
}

}   

int tick_abnormal_statuses(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(target);
    if (pet.hp <= 0) {
        return 0;    
    }

     
     
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!ctx->has_active_abnormal_status(target, id)) {
            continue;
        }
        const AbnormalDamageProfile p = abnormal_damage_profile(static_cast<AbnormalStatusId>(id));
         
        if (id == static_cast<int>(AbnormalStatusId::Silence) && ctx->getPet(1-target).hp <= 0)
            continue;
        if (p.timing != AbnormalDamageTiming::RoundReduction) {
            continue;
        }
        if (p.chance_pct < 100
            && !ctx->roll_legacy_gate(p.chance_pct, 100,
                                      engine_chance(EngineChanceRule::PeriodicAnomaly,
                                                    id, 1 - target, target),
                                      ChanceSingleton::ConsumeDraw)) {
            continue;
        }
        if (pet.hp <= 0) {
            break;    
        }
        deal_anomaly_damage(ctx, target, pet, p,  1 - target);
    }

     
     
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
         
        if (!ade_c1f66584::anomaly_effect(ctx, target, id)) {
            continue;
        }
        if (id == static_cast<int>(AbnormalStatusId::StarBlessing)) {
             
            for (Skills& sk : pet.skills) {
                if (sk.pp < 0 || sk.maxPP < 0) {
                    continue;    
                }
                sk.pp = std::min(sk.maxPP, sk.pp + 2);
            }
        } else if (id == static_cast<int>(AbnormalStatusId::StarWisdom)) {
             
            heal_amount(ctx, target, std::max(1, anomaly_max_hp(pet) / 4));
        }
    }

     
     
     
     
     
     
     
     
     
     
     
    if (ade_c1f66584::anomaly_effect(ctx, target,
            static_cast<int>(AbnormalStatusId::StarRedemption))) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (is_restriction_abnormal_status(static_cast<AbnormalStatusId>(id))) {
                continue;    
            }
            if (!ctx->has_active_abnormal_status(target, id)) {
                continue;
            }
            const int end = ctx->get_abnormal_status_end_round(target, id);
            ctx->set_abnormal_status_end_round(target, id, end + 1);
        }
    }

     
     
     
     
    if (ctx->anomaly_rounds_frozen[target]) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (!ctx->has_active_abnormal_status(target, id)) {
                continue;
            }
            const int end = ctx->get_abnormal_status_end_round(target, id);
            ctx->set_abnormal_status_end_round(target, id, end + 1);
        }
    }

     
     
     
     
     
     
     
     
     
    int expired[kOfficialAbnormalStatusSlotCount] = {0};
    int expired_count = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        const int end = ctx->get_abnormal_status_end_round(target, id);
        if (end > 0 && end <= ctx->roundCount + 1) {
            expired[expired_count++] = id;
        }
    }

     
    for (int i = 0; i < expired_count; ++i) {
        const int id = expired[i];
        const AbnormalDamageProfile p = abnormal_damage_profile(static_cast<AbnormalStatusId>(id));
        if (p.timing != AbnormalDamageTiming::OnExpire || pet.hp <= 0) {
            continue;
        }
        if (p.chance_pct < 100
            && !ctx->roll_legacy_gate(p.chance_pct, 100,
                                      engine_chance(EngineChanceRule::PeriodicAnomaly,
                                                    id, 1 - target, target),
                                      ChanceSingleton::ConsumeDraw)) {
            continue;
        }
        deal_anomaly_damage(ctx, target, pet, p,  1 - target);
    }

     
    for (int i = 0; i < expired_count; ++i) {
        ctx->set_abnormal_status_end_round(target, expired[i], 0);
    }

     
    int derived = 0;
    for (int i = 0; i < expired_count; ++i) {
        if (abnormal_derivation(static_cast<AbnormalStatusId>(expired[i])).group
            == AbnormalDerivationGroup::None) {
            continue;
        }
        derive_anomaly(ctx, target, pet, expired[i],  1 - target);
        ++derived;
    }

     
     
     
     
     
    for (int i = 0; i < expired_count; ++i) {
        const int id = expired[i];
        if (abnormal_derivation(static_cast<AbnormalStatusId>(id)).group
            != AbnormalDerivationGroup::None) {
            continue;
        }
        BattleEvent ev;
        ev.type = EventType::EVENT_ANOMALY_EXPIRED;
        ev.actor = -1;
        ev.target = target;
        ev.amount = id;
        ev.state = static_cast<int>(ctx->currentState);
        ctx->event_center_.emit(ev);
    }

    return derived;
}

int reduce_active_anomaly_rounds(BattleContext* ctx, int target, int delta) {
    if (!ctx || target < 0 || target > 1 || delta <= 0) {
        return 0;
    }
     
    if (ctx->anomaly_rounds_frozen[target]) {
        return 0;
    }
    int reduced = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!ctx->has_active_abnormal_status(target, id)) {
            continue;
        }
        const int end = ctx->get_abnormal_status_end_round(target, id);
         
         
        ctx->set_abnormal_status_end_round(target, id, end - delta);
        ++reduced;
    }
    return reduced;
}

int set_anomaly_rounds(BattleContext* ctx, int target, int status_id, int rounds) {
    if (!ctx || target < 0 || target > 1 || !is_valid_abnormal_status_id(status_id)
        || rounds <= 0) {
        return 0;
    }
     
     
     
    if (!ctx->has_active_abnormal_status(target, status_id)) {
        return 0;    
    }
    ctx->set_abnormal_status_end_round(target, status_id, ctx->roundCount + rounds);
    return 1;
}

int dispel_active_anomalies(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return 0;
    }
    int dispelled = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!ctx->has_active_abnormal_status(target, id)) {
            continue;
        }
        ctx->set_abnormal_status_end_round(target, id, 0);
        ++dispelled;
    }
    return dispelled;
}

int cure_anomalies(BattleContext* ctx, int target, const int* anomaly_ids, int count) {
    if (!ctx || target < 0 || target > 1 || !anomaly_ids || count <= 0) {
        return 0;
    }
    int cured = 0;
    for (int i = 0; i < count; ++i) {
        const int id = anomaly_ids[i];
        if (id < 0 || id > kOfficialAbnormalStatusMaxId) {
            continue;
        }
        if (!ctx->has_active_abnormal_status(target, id)) {
            continue;
        }
        ctx->set_abnormal_status_end_round(target, id, 0);
        ++cured;
    }
    return cured;
}

OffFieldTrueDamageResult deal_off_field_true_damage(BattleContext* ctx, int side, int slot,
                                                    int amount, int actor, int residue_floor) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5 || amount <= 0
        || residue_floor < 0) {
        return OffFieldTrueDamageResult::INVALID;
    }
    if (slot == ctx->on_stage[side]) {
        return OffFieldTrueDamageResult::INVALID;    
    }
    if (ctx->is_vanished(side, slot)) {
        return OffFieldTrueDamageResult::INVALID;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.hp <= 0) {
        return OffFieldTrueDamageResult::INVALID;
    }
    if (ctx->off_field_stats_protected(side, slot)) {
        return OffFieldTrueDamageResult::PROTECTED;    
    }
    const bool would_kill = pet.hp - amount <= residue_floor;
    pet.hp = std::max(residue_floor, pet.hp - amount);
    if (pet.hp <= 0) {
         
        defeat_pet(ctx, side, slot, actor, DefeatCause::DAMAGE);
        return ctx->seerRobot[side].elfPets[slot].hp <= 0 ? OffFieldTrueDamageResult::DEFEATED
                                                          : OffFieldTrueDamageResult::DEALT;
    }
    return would_kill ? OffFieldTrueDamageResult::RESIDUE : OffFieldTrueDamageResult::DEALT;
}

 
 
 
 
 
 
 
 
BreakResult break_round_effects(BattleContext* ctx, int target) {
    if (target < 0 || target > 1) {
        return BreakResult::NO_EFFECTS;
    }

     
     
     
     
     
     
     
     
    if (ctx->is_immune(target, ImmunityType::BREAK, ctx->currentState)) {
        if (!ctx->rule_center_.is_immune_window(target, static_cast<int>(ImmunityType::BREAK),
                                                state_coverage_bit(ctx->currentState),
                                                ctx->roundCount)) {
            ctx->consume_immune(target, ImmunityType::BREAK, ctx->currentState);
        }
        if (ctx->event_center_.has_watchers(EventType::EVENT_REMOVAL_IMMUNED)
            && (ctx->has_round_effects(target) || ctx->rule_center_.has_round_type(target))) {
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_REMOVAL_IMMUNED,
                ctx->opponent(target), target, static_cast<int>(ImmunityType::BREAK)});
        }
        return BreakResult::IMMUNE;
    }

     
     
    if (!ctx->has_round_effects(target) && !ctx->rule_center_.has_round_type(target)) {
        return BreakResult::NO_EFFECTS;
    }

     
    const int prior_epoch = ctx->round_effect_valid_id[target];
    ctx->invalidate_all_round_effects(target);
     
     
    for (auto& [state, both] : ctx->skills_effects.all()) {
        for (auto& [key, node] : both[target]) {
            if (node->scope_ == EffectScope::ON_STAGE && node->valid_id_ == prior_epoch &&
                node->isActionOneShot() && !node->isExpired(ctx->roundCount)) {
                node->valid_id_ = ctx->round_effect_valid_id[target];
            }
        }
    }
     
     
    ctx->rule_center_.clear_round_type(target);
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_BREAK, ctx->opponent(target), target});
    return BreakResult::SUCCESS;
}

 
static bool prevent_lethal(BattleContext* ctx,int actor,int target,int damage,DamageKind kind) {
    if (damage < ctx->getPet(target).hp || ctx->getPet(target).hp <= 0 ||
        !ctx->is_immune(target, ImmunityType::LETHAL_DAMAGE, ctx->currentState)) return false;
    ctx->consume_immune(target, ImmunityType::LETHAL_DAMAGE, ctx->currentState);
    BattleEvent ev{EventType::EVENT_LETHAL_DAMAGE_IMMUNED,actor,target,damage,int(ctx->currentState)};
    ev.damage_kind = int(kind);
    ctx->event_center_.emit(ev);
    return true;
}

 
static void record_landed_hit(BattleContext* ctx, int target, int actor, int amount,
                              DamageKind kind) {
    if (!ctx || target < 0 || target > 1) {
        return;
    }
    const int slot = ctx->on_stage[target];
    if (slot < 0 || slot >= 6) {
        return;
    }
    BattleContext::LastLandedHit& hit = ctx->last_landed_hit[target][slot];
    if (hit.skill_damage_round != ctx->roundCount) hit.round_skill_damage = 0;
    hit.actor = actor;
    hit.amount = amount;
    hit.kind = static_cast<int>(kind);
    hit.valid = true;
    hit.actor_slot = ctx->damage_source_slot(actor);
    hit.state = static_cast<int>(ctx->currentState);
    hit.round = ctx->roundCount;
}

 
 
 
 
 
 
 
 
 
 
static int run_pink_damage(BattleContext* ctx, int target, int amount,
                            DamageKind kind, int actor) {
    ElfPet& pet = ctx->getPet(target);

    int value = amount;
    if (kind == DamageKind::PERCENT) {
        const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
        value = max_hp > 0 ? max_hp * amount / 100 : 0;
        if (value <= 0) {
            return 0;
        }
    }
     
     

    PinkDamageResolved& r = ctx->resolvedPink;
    r = PinkDamageResolved{};
    r.target = target;
    r.actor = actor;
    r.tier = (kind == DamageKind::FIXED) ? PinkDamageTier::FIXED : PinkDamageTier::PERCENT;
    r.raw = value;     
    r.final = value;
    ctx->pink_damage_pipeline_.run(ctx, actor, target);

     
     
     
     
     
    if (r.true_damage > 0) {
        return land_resolved_attack(ctx, target, r.true_damage, DamageKind::TRUE_DMG, actor);
    }
    if (r.final <= 0) {
        return 0;   
    }

     
    if (prevent_lethal(ctx,actor,target,r.final,kind)) return 0;
    const int hp_before = pet.hp;
    pet.hp -= r.final;
    if (pet.hp < 0) {
        pet.hp = 0;
    }
    const int actual_damage = hp_before - pet.hp;

     
     
     
    if (actual_damage > 0) ctx->last_damage_actor[target][ctx->on_stage[target]] = actor;
    record_landed_hit(ctx, target, actor, actual_damage, kind);
    mark_first_exhaust_flag(ctx, actor, target);

     
     
     
     
     
     
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_TAKE_PINK_DAMAGE, actor, target,
                                        actual_damage, static_cast<int>(ctx->currentState)});
    emit_hp_exhausted(ctx, actor, target, kind);
     
     
     
    BattleEvent take_damage_ev{EventType::EVENT_TAKE_DAMAGE, actor, target,
                               actual_damage, static_cast<int>(ctx->currentState)};
    take_damage_ev.damage_kind = static_cast<int>(kind);
    take_damage_ev.lethal_damage = actual_damage > 0 && actual_damage == hp_before;
    ctx->event_center_.emit(take_damage_ev);
    return actual_damage;
}

 
 
 
 
 
 
 
 
 
void deal_damage(BattleContext* ctx, int target, int amount,
                 DamageKind kind, int actor) {
    if (target < 0 || target > 1 || amount <= 0) {
        return;
    }
     
     
     
     
     
     
     
     
     
     
     
     
     
    if (kind == DamageKind::NORMAL && actor >= 0 && actor <= 1 && actor != target
        && ade_c1f66584::anomaly_effect(ctx, actor,
               static_cast<int>(AbnormalStatusId::Submission))) {
        return;
    }
    land_resolved_attack(ctx, target, amount, kind, actor);
}

int land_resolved_attack(BattleContext* ctx, int target, int amount, DamageKind kind, int actor) {
    if (!ctx || target < 0 || target > 1 || amount <= 0) return 0;
    ElfPet& pet = ctx->getPet(target);
    if (pet.hp <= 0) {
         
         
         
         
        emit_hp_exhausted(ctx, actor, target, kind);
        return 0;   
    }

    if (kind == DamageKind::FIXED || kind == DamageKind::PERCENT
        || kind == DamageKind::PERCENT_VALUE) {
        return run_pink_damage(ctx, target, amount, kind, actor);
    }

     
     
    if (actor == 1 - target && (kind == DamageKind::NORMAL ||
        (kind == DamageKind::ATTRIBUTE && !ctx->in_extra_action(actor)))) {
        auto& hit = ctx->last_landed_hit[target][ctx->on_stage[target]];
        if (hit.skill_damage_round != ctx->roundCount) hit.round_skill_damage = 0;
        hit.skill_damage_round = ctx->roundCount;
        hit.round_skill_damage = static_cast<int>(std::min<int64_t>(
            std::numeric_limits<int>::max(), static_cast<int64_t>(hit.round_skill_damage) + amount));
    }
     
     
    const bool ignore_bank = (actor >= 0 && actor <= 1 && ctx->ws.ignore_shield[actor]);
    int broken = 0;
    int remaining = amount;
    if (!ignore_bank && kind == DamageKind::NORMAL) {
         
         
        remaining = pet.shield_bank_.absorb_with_bonus(
            amount, ctx->ws.shield_absorb_bonus_pct[target], &broken);
        ctx->ws.shield_damage_absorbed[target][ctx->on_stage[target]] += amount - remaining;
    }
    if (broken > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, actor, target});
    }
    if (remaining <= 0) {
        return 0;   
    }

     
    if (prevent_lethal(ctx,actor,target,remaining,kind)) return 0;
    const int hp_before = pet.hp;
    pet.hp -= remaining;
    if (pet.hp < 0) {
        pet.hp = 0;
    }
    const int actual_damage = hp_before - pet.hp;

     
     
     
    if (actual_damage > 0) {
        ctx->last_damage_actor[target][ctx->on_stage[target]] = actor;
         
         
        record_landed_hit(ctx, target, actor, remaining, kind);
        mark_first_exhaust_flag(ctx, actor, target);
    }

     
     
     
     
     
     
     
     
     
     
     
    if (kind == DamageKind::TRUE_DMG && actual_damage > 0 && pet.hp > 0
        && ade_c1f66584::anomaly_effect(ctx, target, static_cast<int>(AbnormalStatusId::Resolution))
        && !ctx->ws.anomaly_applied_by_opponent[1 - target]) {
        pet.hp += static_cast<int>(static_cast<int64_t>(actual_damage) * 80 / 100);
    }

    BattleEvent take_damage_ev{EventType::EVENT_TAKE_DAMAGE, actor, target,
                               actual_damage, static_cast<int>(ctx->currentState)};
    take_damage_ev.damage_kind = static_cast<int>(kind);
    take_damage_ev.lethal_damage = actual_damage > 0 && actual_damage == hp_before;
    ctx->event_center_.emit(take_damage_ev);
    emit_hp_exhausted(ctx, actor, target, kind);
    return actual_damage;
}

 
FixedDamageResult deal_true_damage(BattleContext* ctx, int target, int amount, int actor) {
    if (!ctx || target < 0 || target > 1 || amount <= 0) {
        return FixedDamageResult::INVALID_PARAM;
    }
    deal_damage(ctx, target, amount, DamageKind::TRUE_DMG, actor);
    return ctx->getPet(target).hp <= 0 ? FixedDamageResult::TARGET_DEFEATED
                                       : FixedDamageResult::SUCCESS;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
static bool attribute_damage_pierces_limit(BattleContext* ctx, int actor) {
    if (!ctx || actor < 0 || actor > 1) {
        return false;
    }
    bool pierce = false;
     
    constexpr int kActionSelectSkill = 1;    
    if (ctx->roundChoice[actor][0] == kActionSelectSkill) {
        const int slot = ctx->roundChoice[actor][1];
        const auto& skills = ctx->getPet(actor).skills;
        if (slot >= 0 && slot < static_cast<int>(skills.size())
            && skills[static_cast<std::size_t>(slot)].penetration_flags.ignore_damage_limit) {
            pierce = true;
        }
    }
     
    if (!pierce) {
        const RuleCenter::PenetrationQuery q = ctx->rule_center_.query_penetrate(
            actor, RuleCategory::PENETRATE_ATTRIBUTE, ctx->roundCount);
        pierce = q.valid && q.ignore_damage_limit;
    }
    if (pierce) {
        ctx->rule_center_.consume_penetrate(actor, RuleCategory::PENETRATE_ATTRIBUTE,
                                            ctx->roundCount);
    }
    return pierce;
}

FixedDamageResult deal_attribute_damage(BattleContext* ctx, int target, int points,
                                        const int element[2], int actor) {
    if (!ctx || target < 0 || target > 1 || points <= 0 || !element) {
        return FixedDamageResult::INVALID_PARAM;
    }
    if (ctx->getPet(target).hp <= 0) {
        return FixedDamageResult::TARGET_DEFEATED;
    }
    const int defender_elem[2] = {ctx->ws.view_elementalAttributes[target][0],
                                  ctx->ws.view_elementalAttributes[target][1]};
    const double multiplier = Calculation::calculateRestraintMultiples(element, defender_elem);
     
     
    const int amount = static_cast<int>(static_cast<double>(points) * multiplier);
    if (amount <= 0) {
        return FixedDamageResult::SUCCESS;    
    }

    const DamageSnapshot saved = ctx->resolvedDamage;    
    DamageSnapshot& d = ctx->resolvedDamage;
    d = DamageSnapshot{};
    d.attackerId = actor;
    d.defenderId = target;
    d.isRed = true;                  
    d.base = d.afterAdd = d.afterMul = d.final = amount;
    d.skip_routine_block = true;     
    d.attribute_element[0] = element[0];
    d.attribute_element[1] = element[1];

     
    const bool pierce_limit = attribute_damage_pierces_limit(ctx, actor);
    const uint32_t phases = DamagePipeline::phase_bit(DamagePhase::BLOCK)
                          | (pierce_limit ? 0u : DamagePipeline::phase_bit(DamagePhase::CAP));
    ctx->damage_pipeline_.run(ctx, actor, target, phases);
    const int final_amount = d.final;
    ctx->resolvedDamage = saved;     

    if (final_amount <= 0) {
        return FixedDamageResult::SUCCESS;    
    }
     
     
    deal_damage(ctx, target, final_amount, DamageKind::ATTRIBUTE, actor);
    return ctx->getPet(target).hp <= 0 ? FixedDamageResult::TARGET_DEFEATED
                                       : FixedDamageResult::SUCCESS;
}

 
FixedDamageResult deal_pink_damage(BattleContext* ctx, int target, int amount,
                                   DamageKind kind, int actor) {
    if (!ctx || target < 0 || target > 1 || amount <= 0) {
        return FixedDamageResult::INVALID_PARAM;
    }
    if (kind != DamageKind::FIXED && kind != DamageKind::PERCENT
        && kind != DamageKind::PERCENT_VALUE) {
        return FixedDamageResult::INVALID_PARAM;   
    }
     
     
     
    if (actor >= 0 && actor <= 1
        && ctx->rule_center_.is_attack_nullified(actor, ctx->roundCount)) {
        return FixedDamageResult::SUCCESS;    
    }
     
     
     
     
    if (actor >= 0 && actor <= 1 && actor != target
        && ade_c1f66584::anomaly_effect(ctx, actor,
               static_cast<int>(AbnormalStatusId::Submission))) {
        return FixedDamageResult::SUCCESS;    
    }
    deal_damage(ctx, target, amount, kind, actor);
    return ctx->getPet(target).hp <= 0 ? FixedDamageResult::TARGET_DEFEATED
                                       : FixedDamageResult::SUCCESS;
}

 
 
 
 
 
HpZeroResult force_hp_to_zero(BattleContext* ctx, int target, int actor) {
    if (!ctx || target < 0 || target > 1) {
        return HpZeroResult::INVALID_PARAM;
    }
    return force_hp_to_zero_at(ctx, target, ctx->on_stage[target], actor);
}

HpZeroResult force_hp_to_zero_at(BattleContext* ctx, int target, int slot, int actor) {
    if (!ctx || target < 0 || target > 1 || slot < 0 || slot >= 6)
        return HpZeroResult::INVALID_PARAM;
    const bool bench = slot != ctx->on_stage[target];
    ElfPet& pet = ctx->seerRobot[target].elfPets[slot];
    const int hp_before = pet.hp;
    if (hp_before <= 0) {
        return HpZeroResult::TARGET_DOWN;    
    }
    bool short_circuited = ctx->hp_zero_converted[target]
                        || (bench && ctx->off_field_stats_protected(target, slot));
    if (!short_circuited && actor >= 0 && actor <= 1) {
        short_circuited = ctx->is_trait_suppressed(actor, TraitKind::InstantKill);
    }
     
     
    const int kill = static_cast<int>(ImmunityType::INSTANT_KILL);
    const auto bit = state_coverage_bit(ctx->currentState);
    if (!short_circuited && ctx->rule_center_.is_immune(
            target, kill, bit, ctx->roundCount, 0, -1, -1, ctx, nullptr, bench)) {
        ctx->rule_center_.consume_immune(target, kill, bit, ctx->roundCount,
                                         0, -1, -1, ctx, false, ctx, bench);
        short_circuited = true;
    }
    BattleEvent ev{EventType::EVENT_HP_TO_ZERO, actor, target, hp_before,
                   static_cast<int>(ctx->currentState), -1, short_circuited};
    ev.slot = slot;
    ctx->event_center_.emit(ev);
    if (short_circuited) {
        return HpZeroResult::CONVERTED;
    }
    pet.hp = 0;
     
    if (actor >= 0 && actor <= 1) {
        ctx->last_damage_actor[target][slot] = actor;
        ctx->last_landed_hit[target][slot].actor_slot = ctx->damage_source_slot(actor);
    }
    if (bench) defeat_pet(ctx, target, slot, actor, DefeatCause::INSTANT_KILL);
    return HpZeroResult::EXECUTED;
}

int seal_skill(BattleContext* ctx, int source, int target, int effect_id, bool attribute,
               bool attack, int count, int duration_rounds, bool penetrable, int source_slot,
               EffectScope scope, bool hit_invalid, int chance_pct, bool consumed_when_pierced) {
    if (!ctx || source < 0 || source > 1 || target < 0 || target > 1) {
        return 0;
    }
     
     
     
     
    if (count <= 0 && duration_rounds <= 0) {
        return 0;
    }
    if (!attribute && !attack) {
        return 0;
    }
     
     
    SealKind kind = (attribute && attack) ? SealKind::SEAL_ALL
        : (attack ? SealKind::SEAL_ATTACK : SealKind::SEAL_ATTRIBUTE);
    if (hit_invalid && attribute && !attack) {
        kind = SealKind::SEAL_ATTRIBUTE_HIT;
    }
     
    if (kind == SealKind::SEAL_ALL) penetrable = false;
     
     
     
    std::function<bool(BattleContext*, int, int, bool)> condition = nullptr;
    if (chance_pct < 100) {
        const int chance = chance_pct <= 0 ? 0 : chance_pct;
        condition = [chance, effect_id, source](BattleContext* c, int user, int, bool) {
            if (chance <= 0) {
                return false;
            }
            return c->roll_legacy_gate(chance, 100,
                                       engine_chance(EngineChanceRule::SkillSeal, effect_id, source, user),
                                       ChanceSingleton::SkipDraw);
        };
    }
     
     
    if (duration_rounds > 0) {
        return ctx->rule_center_.grant_seal(source, source_slot, effect_id, target, kind,
                                             0, duration_rounds, penetrable, scope,
                                            std::move(condition), ctx->round_effect_valid_id[source],
                                            consumed_when_pierced,
                                             
                                             
                                            ctx->currentState < State::BATTLE_FIRST_ACTION_START
                                                ? ctx->roundCount
                                                : ctx->round_effect_start_round(source, duration_rounds));
    }
    return ctx->rule_center_.grant_seal(source, source_slot, effect_id, target, kind,
                                        count,  0, penetrable, scope,
                                        std::move(condition), ctx->round_effect_valid_id[source],
                                        consumed_when_pierced);
}

 
int pp_restore_slot(BattleContext* ctx, int side, int pet_slot, int skill_slot) {
    if (!ctx || side < 0 || side > 1 || pet_slot < 0 || pet_slot > 5 || skill_slot < 0
        || skill_slot > 4) {
        return 0;
    }
    Skills& skill = ctx->seerRobot[side].elfPets[pet_slot].skills[skill_slot];
    if (skill.pp == -1 || skill.maxPP <= 0 || skill.pp >= skill.maxPP) {
        return 0;
    }
    const int restored = skill.maxPP - skill.pp;
    skill.pp = skill.maxPP;
    return restored;
}

int pp_restore_points(BattleContext* ctx, int target, int slot, int points) {
    if (!ctx || target < 0 || target > 1 || slot < 0 || slot > 4 || points <= 0) {
        return 0;
    }
    Skills& skill = ctx->getPet(target).skills[slot];
    if (skill.pp == -1 || skill.maxPP <= 0) {
        return 0;
    }
    const int restored = std::min(points, skill.maxPP - skill.pp);
    if (restored <= 0) {
        return 0;
    }
    skill.pp += restored;
    return restored;
}

void hit_effect_invalid(BattleContext* ctx, int target, HitInvalidMode mode,
                        int count, bool is_attribute_skill, int source_id) {
    if (!ctx || target < 0 || target > 1 || count <= 0) {
        return;
    }
     
     
     
    ctx->rule_center_.grant_hit_invalid(target,  -1, source_id, static_cast<int>(mode),
                                        count, is_attribute_skill);
}

StatChangeResult stat_change(BattleContext* ctx, int target, int stat, int delta) {
     
     
     
     
     
    if (!ctx || target < 0 || target > 1
        || stat < 0 || stat >= BattleContext::kAbilityLevelSlotCount) {
        return StatChangeResult::INVALID_PARAM;
    }
     
     
     
    if (delta > 0 && ctx->is_immune(target, ImmunityType::STAT_BOOST, ctx->currentState)) {
        return StatChangeResult::BLOCKED;
    }
    int& level = ctx->ability_levels[target][stat];    
     
     
    const int new_level = static_cast<int>(std::clamp<int64_t>(
        static_cast<int64_t>(level) + delta, -6, 6));
    if (new_level == level && delta != 0) {
        return StatChangeResult::AT_CAP;
    }
     
    write_ability_level(ctx, target, stat, new_level);
    return StatChangeResult::SUCCESS;
}

 
static int heal_impl(BattleContext* ctx, int target, int heal_amount) {
    ElfPet& pet = ctx->getPet(target);
     
     
     
    if (pet.id < 0) {
        ctx->ws.last_heal_amount[target] = 0;
        return 0;
    }
     
     
     
     
     
    const int t_slot = ctx->on_stage[target];
    if (t_slot >= 0 && t_slot < 6 && ctx->pet_death_notified[target][t_slot]) {
        ctx->ws.last_heal_amount[target] = 0;
        return 0;
    }
    if (heal_amount <= 0) {
        ctx->ws.last_heal_amount[target] = 0;
        return 0;
    }
    if (skill_heal::Scope::self(ctx, target)) {
         
        const auto& convert = ctx->ws.skill_heal_conversion[target];
        if (convert.denominator > 0 && convert.source_epoch == ctx->watcher_valid_id[1-target] &&
            convert.target_epoch == ctx->watcher_valid_id[target]) {
            deal_true_damage(ctx, target, heal_amount / convert.denominator, 1-target);
            ctx->ws.last_heal_amount[target] = 0;
            return 0;
        }
        const int source = 1 - target;
        const auto& slots = ctx->getPet(source).on_stage_storage;
        for (int channel : {skill_heal::convert, skill_heal::deny}) {
            auto it = slots.find(skill_heal::key + channel);
            if (it == slots.end()) continue;
            auto* block = std::any_cast<skill_heal::Block>(&it->second);
            if (!block || block->round != ctx->roundCount ||
                block->epoch != ctx->round_effect_valid_id[source] ||
                block->target_epoch != ctx->watcher_valid_id[target]) continue;
            if (block->denom > 0)
                deal_pink_damage(ctx, target, heal_amount / block->denom, DamageKind::PERCENT_VALUE, source);
            ctx->ws.last_heal_amount[target] = 0;
            return 0;
        }
         
        if (ctx->is_immune(target, ImmunityType::SKILL_HEAL_BLOCK, ctx->currentState)) {
            ctx->ws.last_heal_amount[target] = 0;
            return 0;
        }
    }
     
     
    if (ctx->is_immune(target, ImmunityType::HEAL_BLOCK, ctx->currentState)) {
        if (ctx->event_center_.has_watchers(EventType::EVENT_HEAL_BLOCKED)) {
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_HEAL_BLOCKED, -1, target,
                                               heal_amount, static_cast<int>(ctx->currentState)});
        }
        ctx->ws.last_heal_amount[target] = 0;
        return 0;
    }
    const bool redemption = ade_c1f66584::anomaly_effect(ctx, target,
        static_cast<int>(AbnormalStatusId::StarRedemption));
    heal_amount = scaled_heal_amount(heal_amount, ctx->heal_mod_pct[target], redemption);
    const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    const int hp_before = pet.hp;
    pet.hp = std::min(max_hp, pet.hp + heal_amount);
    const int actual = pet.hp - hp_before;
    ctx->ws.last_heal_amount[target] = actual;
     
     
    if (actual > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_HEAL_RESTORED, -1, target,
                                            actual, static_cast<int>(ctx->currentState)});
    } else if (heal_amount > 0 && hp_before > 0 && hp_before == max_hp
               && ctx->event_center_.has_watchers(EventType::EVENT_HEAL_AT_FULL)) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_HEAL_AT_FULL, -1, target,
                                            heal_amount, static_cast<int>(ctx->currentState)});
    }
    return actual;
}

HealResult heal(BattleContext* ctx, int target, int fraction_denom) {
    if (!ctx || target < 0 || target > 1) {
        return HealResult::INVALID_PARAM;
    }
    ElfPet& pet = ctx->getPet(target);
    const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    int heal_amount = 0;
    if (fraction_denom > 0) {
        heal_amount = max_hp > 0 ? max_hp / fraction_denom : 0;
    } else {
        heal_amount = max_hp;   
    }
    heal_impl(ctx, target, heal_amount);
    return HealResult::SUCCESS;
}

HealResult heal_amount(BattleContext* ctx, int target, int amount) {
    if (!ctx || target < 0 || target > 1 || amount < 0) {
        return HealResult::INVALID_PARAM;
    }
    heal_impl(ctx, target, amount);
    return HealResult::SUCCESS;
}

int reset_hp(BattleContext* ctx, int target, int pct) {
    if (!ctx || target < 0 || target > 1 || pct < 0) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(target);
    const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        return 0;    
    }
    if (pct > 100) {
        pct = 100;
    }
    const int before = pet.hp;
     
     
    pet.hp = max_hp * pct / 100;
    return pet.hp - before;
}

static int clear_stat_boosts_impl(BattleContext* ctx, int target, int actor) {
    if (!ctx || target < 0 || target > 1) {
        return 0;
    }
    if (ctx->ws.hit_levels_set) ctx->ws.hit_purge.targeted[target] = true;
     
     
    if (ctx->is_immune(target, ImmunityType::STAT_CLEAR, ctx->currentState)) {
        if (ctx->event_center_.has_watchers(EventType::EVENT_REMOVAL_IMMUNED)
            && std::ranges::any_of(ctx->ability_levels[target], [](int level){ return level > 0; })) {
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_REMOVAL_IMMUNED,
                ctx->opponent(target), target, static_cast<int>(ImmunityType::STAT_CLEAR)});
        }
        return 0;
    }
    int* levels = ctx->ability_levels[target];
    int cleared = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (levels[i] > 0) {   
             
             
            if (ctx->ws.hit_levels_set) ctx->ws.hit_purge.removed[target][i] = true;
            write_ability_level(ctx, target, i, 0);
            ++cleared;
        }
    }
     
    if (cleared > 0) {
        BattleEvent lost_ev{EventType::EVENT_STAT_BOOSTS_LOST, actor, target, cleared};
        lost_ev.stat_loss_kind = 0;    
        ctx->event_center_.emit(lost_ev);
    }
    return cleared;   
}

int clear_stat_boosts(BattleContext* ctx, int target) {
    return clear_stat_boosts_impl(ctx, target, -1);
}

int clear_stat_boosts_as(BattleContext* ctx, int target, int actor) {
    const int cleared = clear_stat_boosts_impl(ctx, target, actor);
    if (cleared > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_STAT_REMOVED, actor, target,
                                            cleared, static_cast<int>(ctx->currentState)});
    }
    return cleared;
}

 
 
 
 
int consume_shield(BattleContext* ctx, int target, int amount, int* broken_count) {
    if (!ctx || target < 0 || target > 1 || amount < 0) {
        if (broken_count) {
            *broken_count = 0;
        }
        return 0;
    }
    int broken = 0;
    const int consumed = ctx->getPet(target).shield_bank_.consume(amount, &broken);
    for (int i = 0; i < broken; ++i) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, -1, target});
    }
    if (broken_count) {
        *broken_count = broken;
    }
    return consumed;
}

int clear_stat_drops(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return 0;
    }
     
     
     
     
     
     
    if (ctx->is_immune(target, ImmunityType::STAT_DROP_LOCK, ctx->currentState)) {
        return 0;
    }
    int* levels = ctx->ability_levels[target];
    int cleared = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (levels[i] < 0) {   
            write_ability_level(ctx, target, i, 0);    
            ++cleared;
        }
    }
    return cleared;
}

StatDropResult stat_drop_piercing(BattleContext* ctx, int target, int stat, int amount) {
     
    if (!ctx || target < 0 || target > 1
        || stat < 0 || stat >= BattleContext::kAbilityLevelSlotCount || amount <= 0) {
        return StatDropResult::INVALID_PARAM;
    }
     
     
     
    int& level = ctx->ability_levels[target][stat];
    if (level <= -6) {
        return StatDropResult::AT_FLOOR;
    }
    const int new_level = std::max(level - amount, -6);
     
     
    write_ability_level(ctx, target, stat, new_level);
    return StatDropResult::SUCCESS;
}

bool crit_defense_break(BattleContext* ctx, int defender, int skill_type) {
    if (!ctx || defender < 0 || defender > 1) {
        return false;
    }
     
    if (skill_type != 0 && skill_type != 1) {
        return false;
    }
     
     
    const int stat = skill_type + 2;
    int& level = ctx->ability_levels[defender][stat];
    if (level <= 0) {
        return false;    
    }
    write_ability_level(ctx, defender, stat, 0);    
    return true;
}

 
 
 
 
 
static int transfer_boosts_impl(BattleContext* ctx, int from, int to, int actor) {
    if (!ctx || from < 0 || from > 1 || to < 0 || to > 1 || from == to) {
        return 0;
    }
    if (ctx->is_immune(from, ImmunityType::STAT_CLEAR, ctx->currentState)) {
        if (ctx->event_center_.has_watchers(EventType::EVENT_REMOVAL_IMMUNED)
            && std::ranges::any_of(ctx->ability_levels[from], [](int level){ return level > 0; })) {
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_REMOVAL_IMMUNED,
                ctx->opponent(from), from, static_cast<int>(ImmunityType::STAT_CLEAR)});
        }
        return 0;
    }
    int* src_levels = ctx->ability_levels[from];
    int moved = 0, increased = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = src_levels[i];
        if (lv <= 0) {
            continue;   
        }
        write_ability_level(ctx, from, i, 0);    
        int gained = ctx->ability_levels[to][i] + lv;
        if (gained > 6) {
            gained = 6;    
        }
         
         
         
        if (ctx->is_immune(to, ImmunityType::STAT_BOOST, ctx->currentState)) {
            ++moved;
            continue;
        }
        if (gained > ctx->ability_levels[to][i]) ++increased;
        write_ability_level(ctx, to, i, gained);
        ++moved;
    }
     
    if (moved > 0) {
        BattleEvent lost_ev{EventType::EVENT_STAT_BOOSTS_LOST,  to, from, moved};
        lost_ev.stat_loss_kind = 1;    
        ctx->event_center_.emit(lost_ev);
    }
    if (actor >= 0 && moved > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_STAT_REMOVED, actor, from,
                                            moved, static_cast<int>(ctx->currentState)});
    }
    return increased;
}

int transfer_stat_boosts(BattleContext* ctx, int from, int to) {
    return transfer_boosts_impl(ctx, from, to, -1);
}

int transfer_stat_boosts_as(BattleContext* ctx, int from, int to, int actor) {
    return transfer_boosts_impl(ctx, from, to, actor);
}

 
StatDropResult stat_drop(BattleContext* ctx, int target, int stat, int amount, int actor) {
     
    if (!ctx || target < 0 || target > 1
        || stat < 0 || stat >= BattleContext::kAbilityLevelSlotCount || amount <= 0) {
        return StatDropResult::INVALID_PARAM;
    }
     
     
     
     
     
     
    if (actor >= 0 && actor <= 1
        && ctx->rule_center_.has_attach_ban(actor, RuleCenter::kAttachBanStatDrop,
                                            state_coverage_bit(ctx->currentState),
                                            ctx->roundCount)) {
        return StatDropResult::IMMUNE;
    }
     
     
     
    if (!ctx->rule_center_.has_attach_pierce(ctx, actor, kPierceStatDrop, ctx->roundCount)
        && ctx->resolve_immunity(target, ImmunityType::STAT_DROP, ctx->currentState)) {
        return StatDropResult::IMMUNE;
    }
     
     
    int& level = ctx->ability_levels[target][stat];
    if (level <= -6) {
        return StatDropResult::AT_FLOOR;   
    }
    const int new_level = std::max(level - amount, -6);   
    write_ability_level(ctx, target, stat, new_level);    
    return StatDropResult::SUCCESS;
}

 
 
StatReversalResult stat_reversal(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return StatReversalResult::NOTHING;
    }
     
     
    if (ctx->is_immune(target, ImmunityType::STAT_DROP_LOCK, ctx->currentState)) {
        return StatReversalResult::BLOCKED;
    }
    int* levels = ctx->ability_levels[target];
    bool any_reversed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (levels[i] < 0) {     
             
             
            if (ctx->is_immune(target, ImmunityType::STAT_BOOST, ctx->currentState)) {
                continue;
            }
            write_ability_level(ctx, target, i, -levels[i]);
            any_reversed = true;
        }
    }
    return any_reversed ? StatReversalResult::REVERSED : StatReversalResult::NOTHING;
}

 
StatReversalResult stat_boost_reversal(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return StatReversalResult::NOTHING;
    }
     
    if (ctx->resolve_immunity(target, ImmunityType::STAT_DROP, ctx->currentState)) {
        return StatReversalResult::BLOCKED;
    }
     
    int* levels = ctx->ability_levels[target];
    bool any_reversed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (levels[i] > 0) {    
            write_ability_level(ctx, target, i, -levels[i]);    
            any_reversed = true;
        }
    }
    return any_reversed ? StatReversalResult::REVERSED : StatReversalResult::NOTHING;
}

namespace {

 
EffectResult effect_set_guaranteed_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.guaranteed_first[owner] = args.int_args[2];   
    return EffectResult::kOk;
}

}   

void grant_guaranteed_first(BattleContext* ctx, int owner, int tier) {
    if (!ctx || owner < 0 || owner > 1 || tier <= 0) {
        return;
    }
     
     
    Effect e(999201, 0, 0, 0, EffectArgs(std::vector<int>{owner, owner ^ 1, tier}),
             &effect_set_guaranteed_first);   
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  2, ctx->roundCount);
    ce->once_ = true;
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
}

FixedDamageResult fixed_damage(BattleContext* ctx, int target, int amount) {
    if (!ctx || target < 0 || target > 1 || amount < 0) {
        return FixedDamageResult::INVALID_PARAM;
    }
    ElfPet& pet = ctx->getPet(target);
    if (pet.hp <= 0) {
         
         
        emit_hp_exhausted(ctx, -1, target, DamageKind::FIXED);
        return FixedDamageResult::TARGET_DEFEATED;
    }
    deal_damage(ctx, target, amount, DamageKind::FIXED, -1);
    return FixedDamageResult::SUCCESS;
}

PpReduceResult pp_reduce(BattleContext* ctx, int target, int amount) {
    if (!ctx || target < 0 || target > 1 || amount <= 0) {
        return PpReduceResult::INVALID_PARAM;
    }
    ElfPet& pet = ctx->getPet(target);
    bool changed = false;
    int slot = 0;
    for (Skills& skill : pet.skills) {
        if (skill.pp == -1) {
            ++slot;
            continue;   
        }
        const int before = skill.pp;
        skill.pp = std::max(0, skill.pp - amount);
        if (skill.pp != before) {
            changed = true;
            ctx->event_center_.emit(BattleEvent{
                EventType::EVENT_PP_REDUCED,  -1, target,
                 before - skill.pp, static_cast<int>(ctx->currentState),
                 -1,  false,  slot});
        }
        ++slot;
    }
    return changed ? PpReduceResult::SUCCESS : PpReduceResult::INVALID_PARAM;
}

PpReduceResult pp_zero_slot(BattleContext* ctx, int target, int slot, int actor) {
    if (!ctx || target < 0 || target > 1 || slot < 0
        || slot >= static_cast<int>(ctx->getPet(target).skills.size())) {
        return PpReduceResult::INVALID_PARAM;
    }
    Skills& skill = ctx->getPet(target).skills[static_cast<std::size_t>(slot)];
    if (skill.pp == -1) {
        return PpReduceResult::INVALID_PARAM;   
    }
    if (skill.pp <= 0) {
        return PpReduceResult::SUCCESS;   
    }
     
     
    const int before = skill.pp;
    const int active = ctx->on_stage[target];
    const int retain = ctx->pp_retain_pet[target][active];
    if (actor == 1 - target && retain > 0) {
        skill.pp = std::min(before, retain);
        ctx->event_center_.emit(BattleEvent{
            EventType::EVENT_PP_REDUCED, actor, target, before,
            static_cast<int>(ctx->currentState),
             -1,  true,  slot});
        return PpReduceResult::SUCCESS;
    }
    skill.pp = 0;
    ctx->event_center_.emit(BattleEvent{
        EventType::EVENT_PP_REDUCED,  -1, target,
         before, static_cast<int>(ctx->currentState),
         -1,  false,  slot});
    return PpReduceResult::SUCCESS;
}

int pp_restore(BattleContext* ctx, int target, int amount, bool only_empty) {
    if (!ctx || target < 0 || target > 1 || amount <= 0) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(target);
    int changed = 0;
    for (Skills& skill : pet.skills) {
        if (skill.pp == -1) {
            continue;   
        }
        if (only_empty && skill.pp != 0) {
            continue;   
        }
        if (skill.pp >= skill.maxPP) {
            continue;   
        }
        const int before = skill.pp;
        skill.pp = std::min(skill.maxPP, skill.pp + amount);
        if (skill.pp != before) {
            ++changed;
        }
    }
    return changed;
}

RemoveRoundEffectsResult remove_round_effects(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return RemoveRoundEffectsResult::INVALID_PARAM;
    }
    switch (break_round_effects(ctx, target)) {
        case BreakResult::SUCCESS:    return RemoveRoundEffectsResult::SUCCESS;
        case BreakResult::NO_EFFECTS: return RemoveRoundEffectsResult::NONE;
        case BreakResult::IMMUNE:     return RemoveRoundEffectsResult::IMMUNE;
    }
    return RemoveRoundEffectsResult::INVALID_PARAM;
}

 
static DrainHpResult absorb_points(BattleContext* ctx, int actor, int target, int amount,
                                   DamageKind kind) {
    const auto taken = absorb_hp::settle(ctx, target, amount,
        [&] { deal_pink_damage(ctx, target, amount, kind, actor); },
        [&](int n) { heal_impl(ctx, actor, n); });
    return taken.down ? DrainHpResult::TARGET_DEFEATED : DrainHpResult::SUCCESS;
}

DrainHpResult drain_hp(BattleContext* ctx, int actor, int target, int fraction_denom) {
    if (!ctx || actor < 0 || actor > 1 || target < 0 || target > 1
        || fraction_denom <= 0 || actor == target) {
        return DrainHpResult::INVALID_PARAM;
    }
    const ElfPet& defender = ctx->getPet(target);
     
     
     
    const int max_hp = std::max(1, defender.numericalBase[NumericalPropertyIndex::HP]);
    const int amount = std::max(1, max_hp / fraction_denom);
    return absorb_points(ctx, actor, target, amount, DamageKind::PERCENT_VALUE);
}

 
DrainHpResult drain_hp_amount(BattleContext* ctx, int actor, int target, int amount) {
    if (!ctx || actor < 0 || actor > 1 || target < 0 || target > 1
        || amount <= 0 || actor == target) {
        return DrainHpResult::INVALID_PARAM;
    }
    return absorb_points(ctx, actor, target, amount, DamageKind::FIXED);
}


 
 
 
 
 
 

namespace {

 
 
 
 
 
int hp_after_raise(int base, int pct) {
    return static_cast<int>((static_cast<long long>(base) * (100 + pct)) / 100);
}
int hp_after_reduce(int base, int pct) {
    const long long raw = static_cast<long long>(base) * (100 - pct);
     
    return static_cast<int>((raw + 99) / 100);
}

}  

int count_dead(const BattleContext* ctx, int side, DeadScope scope) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
     
    const bool exclude_on_stage =
        (scope == DeadScope::OFF_FIELD || scope == DeadScope::NOT_ON_STAGE);
    const int on_stage_slot = ctx->on_stage[side];
    int n = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->is_vanished(side, slot)) {
            continue;    
        }
        if (exclude_on_stage && slot == on_stage_slot) {
            continue;
        }
        if (ctx->seerRobot[side].elfPets[slot].hp <= 0) {
            ++n;
        }
    }
     
     
    if (scope == DeadScope::NOT_ON_STAGE || scope == DeadScope::ALL) {
        n += ctx->count_extra_spirits(side, ExtraSpiritState::DEAD);
    }
    return n;
}

int reduce_max_hp_pct(BattleContext* ctx, int side, int slot, int pct, int floor) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6 || pct <= 0) {
        return -1;
    }
    if (ctx->is_vanished(side, slot)) {
        return -1;    
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    int& max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    const int before = max_hp;
    int after = hp_after_reduce(before, pct);
    if (floor < 1) {
        floor = 1;
    }
     
     
    if (after < floor) {
        after = floor;
    }
    max_hp = after;
    if (pet.hp > max_hp) {
        pet.hp = max_hp;    
    }
    return after;
}

int raise_max_hp_pct(BattleContext* ctx, int side, int slot, int pct) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6 || pct <= 0) {
        return -1;
    }
    if (ctx->is_vanished(side, slot)) {
        return -1;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    int& max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    max_hp = hp_after_raise(max_hp, pct);
    return max_hp;    
}

int reduce_max_hp_flat(BattleContext* ctx, int side, int slot, int amount, int floor) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6 || amount <= 0) {
        return -1;
    }
    if (ctx->is_vanished(side, slot)) {
        return -1;    
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    int& max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    int after = max_hp - amount;
    if (floor < 1) {
        floor = 1;
    }
     
     
    if (after < floor) {
        after = floor;
    }
    max_hp = after;
    if (pet.hp > max_hp) {
        pet.hp = max_hp;    
    }
    return after;
}

int raise_max_hp_flat(BattleContext* ctx, int side, int slot, int amount) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6 || amount <= 0) {
        return -1;
    }
    if (ctx->is_vanished(side, slot)) {
        return -1;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    pet.numericalBase[NumericalPropertyIndex::HP] += amount;
    return pet.numericalBase[NumericalPropertyIndex::HP];    
}

DefeatResult defeat_pet(BattleContext* ctx, int side, int slot, int actor, DefeatCause cause) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return DefeatResult::INVALID;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.hp > 0) {
        return DefeatResult::NOT_DOWN;    
    }
    if (ctx->pet_death_notified[side][slot]) {
        return DefeatResult::ALREADY_DEAD;    
    }
     
     
     
     
    for (const DeathInterceptor& ic : ctx->death_interceptors) {
        if (!ic.fn) {
            continue;
        }
        if (cause == DefeatCause::HP_CONSUME && !ic.sees_hp_consume) {
            continue;
        }
        if (ic.fn(ctx, side, slot, actor, cause) && pet.hp > 0) {
            return DefeatResult::INTERCEPTED;    
        }
    }
    ctx->pet_death_notified[side][slot] = true;
     
    ctx->clear_hp_consume_marks(side, slot);
    BattleEvent ev{EventType::EVENT_DEATH, actor, side, 0};
    ev.state = static_cast<int>(ctx->currentState);
    ev.slot = slot;
    ev.cause = static_cast<int>(cause);
    ctx->event_center_.emit(ev);
     
     
     
     
     
     
     
     
     
     
    BattleEvent opp{EventType::EVENT_OPPONENT_DEFEATED, actor, side, 0};
    opp.state = ev.state;
    opp.slot = slot;
    opp.cause = ev.cause;
    ctx->event_center_.emit(opp);
    return DefeatResult::DEFEATED;
}

int revive_pet(BattleContext* ctx, int side, int slot, int hp) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6 || hp <= 0) {
        return -1;
    }
    if (ctx->is_vanished(side, slot)) {
        return -1;    
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
     
     
    if (pet.id < 0) {
        return -1;
    }
    const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (hp > max_hp) {
        hp = max_hp;
    }
    pet.hp = hp;
     
    ctx->pet_death_notified[side][slot] = false;
    return hp;
}

VanishResult vanish_spirit(BattleContext* ctx, int side, int slot, int actor) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return VanishResult::INVALID;
    }
    if (ctx->is_vanished(side, slot)) {
        return VanishResult::ALREADY_VANISHED;    
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    pet.hp = 0;                                               
    pet.numericalBase[NumericalPropertyIndex::HP] = 0;        
     
     
    ctx->pet_death_notified[side][slot] = true;
    BattleEvent ev{EventType::EVENT_VANISH, actor, side, 0};
    ev.state = static_cast<int>(ctx->currentState);
    ev.slot = slot;
    ctx->event_center_.emit(ev);
    return VanishResult::VANISHED;
}

int vanish_dead_spirits(BattleContext* ctx, int side, int count, bool include_extra) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    int done = 0;
    const bool unlimited = (count <= 0);
    for (int slot = 0; slot < 6; ++slot) {
        if (!unlimited && done >= count) {
            break;
        }
        if (ctx->is_vanished(side, slot)) {
            continue;
        }
        if (ctx->seerRobot[side].elfPets[slot].hp > 0) {
            continue;    
        }
        if (vanish_spirit(ctx, side, slot, -1) == VanishResult::VANISHED) {
            ++done;
        }
    }
     
     
     
    if (include_extra && (unlimited || done < count)) {
        for (ExtraSpirit& es : ctx->extra_spirits[side]) {
            if (!unlimited && done >= count) {
                break;
            }
            if (es.state != ExtraSpiritState::DEAD) {
                continue;
            }
            es.state = ExtraSpiritState::VANISHED;
            ++done;
        }
    }
    return done;
}

void register_death_interceptor(BattleContext* ctx, DeathInterceptor interceptor) {
    if (!ctx) {
        return;
    }
    if (interceptor.source_effect_id != 0) {
         
        std::erase_if(ctx->death_interceptors, [&](const DeathInterceptor& old) {
            return old.source_effect_id == interceptor.source_effect_id && old.owner == interceptor.owner;
        });
    }
    ctx->death_interceptors.push_back(std::move(interceptor));
}

void remove_death_interceptors(BattleContext* ctx, int source_effect_id) {
    if (!ctx) {
        return;
    }
    std::vector<DeathInterceptor>& v = ctx->death_interceptors;
    v.erase(std::remove_if(v.begin(), v.end(),
                           [source_effect_id](const DeathInterceptor& ic) {
                               return ic.source_effect_id == source_effect_id;
                           }),
            v.end());
}

void sync_pending_deaths(BattleContext* ctx) {
    if (!ctx) {
        return;
    }
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 6; ++slot) {
            if (ctx->is_vanished(side, slot)) {
                continue;    
            }
            if (ctx->seerRobot[side].elfPets[slot].hp > 0) {
                 
                if (ctx->pet_death_notified[side][slot]) {
                    ctx->pet_death_notified[side][slot] = false;
                }
                continue;
            }
             
            defeat_pet(ctx, side, slot, -1, DefeatCause::EFFECT);
        }
    }
}
