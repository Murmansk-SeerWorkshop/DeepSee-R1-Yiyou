 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "limited_skill.h"

namespace {

 
EffectResult effect_402_second_mover_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_456_low_hp_execute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || threshold <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp >= threshold) {
        return EffectResult::kOk;    
    }
    g_core->force_hp_to_zero(ctx, target, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_459_def_scaling_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int def =
        ctx->getPet(target).numericalProperties[NumericalPropertyIndex::DEFENSE];
    const int value = def * pct / 100;
    if (value <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, value, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_544_cure_triple(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core || !g_core->cure_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int triple[] = {static_cast<int>(AbnormalStatusId::Burn),
                          static_cast<int>(AbnormalStatusId::Frostbite),
                          static_cast<int>(AbnormalStatusId::Poison)};
    g_core->cure_anomalies(ctx, owner, triple, 3);
    return EffectResult::kOk;
}

 
EffectResult effect_806_watch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) return EffectResult::kOk;
    const int owner = args.int_args[0];
     
    if (owner < 0 || owner > 1 || ctx->round_effect_valid_id[owner] != args.int_args[2])
        return EffectResult::kOk;
    if (executed_skill_this_round(ctx, 1 - owner) && executed_skill_is_attack(ctx, 1 - owner))
        all_stats_up(ctx, owner, args.int_args[1]);
    return EffectResult::kOk;
}

 
EffectResult effect_806_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int boost = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    limited_skill::during(ctx, owner, 806, EventType::EVENT_SKILL_USED, rounds,
        [owner, boost](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - owner) return;
            const State when = c->is_second_mover(ev.actor)
                ? State::BATTLE_SECOND_AFTER_ACTION : State::BATTLE_FIRST_AFTER_ACTION;
            Effect e(806, 0, ev.actor, 0,
                     EffectArgs(std::vector<int>{owner, boost, c->round_effect_valid_id[owner]}),
                     &effect_806_watch);
            auto node = std::make_unique<ContinuousEffect>(e, when, ev.actor, 1, c->roundCount);
            node->once_ = true;
            node->source_id_ = 806;
            c->register_skill_effect(when, ev.actor, std::move(node));
        });
    return EffectResult::kOk;
}

EffectResult effect_826_apply(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[1];
    g_core->attach_random_anomalies(ctx, 1 - owner, anomaly_pool_all(), count, 100, owner,
                                    ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_826_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
     
    limited_skill::watch(ctx, owner, 826, EventType::EVENT_OPPONENT_DEFEATED, WatcherScope::ON_STAGE, 1,
        [owner, count](BattleContext* battle, const BattleEvent& event) {
            if (event.actor != owner || event.target != 1 - owner) return false;
            register_next_rounds_effect(battle, State::BATTLE_ROUND_START, owner, 826, 1,
                                        {owner, count}, &effect_826_apply);
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_859_absorb_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->transfer_stat_boosts
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
     
    if (g_core->transfer_stat_boosts(ctx, target, owner) <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const int value = max_hp_of(ctx, target) / denom;
    if (value > 0) {
        g_core->deal_pink_damage(ctx, target, value, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_894_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    int drain = amount;
    if (ctx->getPet(owner).hp < ctx->getPet(target).hp) {
        drain *= 2;    
    }
    (void)absorb_hp::take(ctx, owner, target, drain, DamageKind::FIXED);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(402, effect_402_second_mover_extra);
SKILL_EFFECT(456, effect_456_low_hp_execute);
SKILL_EFFECT(459, effect_459_def_scaling_pink);
SKILL_EFFECT(544, effect_544_cure_triple);
SKILL_EFFECT(806, effect_806_window);
SKILL_EFFECT(826, effect_826_window);
SKILL_EFFECT(859, effect_859_absorb_boosts);
SKILL_EFFECT(894, effect_894_drain);
