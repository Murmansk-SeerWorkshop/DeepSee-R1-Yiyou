 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "ade_d43d5761_carrier.h"

#include "../bailuo_runtime.h"

namespace {

 
 
 
EffectResult effect_2470_self_reversal_else_clear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops && g_core->clear_stat_drops(ctx, owner) > 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2471_chance_anomaly_else_break(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
     
    const int chance = args.int_count > 2 && args.int_args[2] > 0 ? args.int_args[2] : 100;
    const int anomaly = args.int_count > 3 && is_valid_abnormal_status_id(args.int_args[3])
        ? args.int_args[3]
        : static_cast<int>(AbnormalStatusId::Submission);
    const int self_fallback = args.int_count > 4 && is_valid_abnormal_status_id(args.int_args[4])
        ? args.int_args[4]
        : static_cast<int>(AbnormalStatusId::Berserk);
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r =
        g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    const bool landed = anomaly_triggered(r);
    if (landed) {
        return EffectResult::kOk;
    }
     
     
    if (g_core->break_round_effects) {
        g_core->break_round_effects(ctx, target);
    }
     
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner, ctx->roundCount, 1, false,
        [owner, self_fallback](BattleContext* c, const BattleEvent& e) {
            if (e.actor == owner)
                g_core->apply_anomaly(c, owner, self_fallback, random_anomaly_duration(), owner);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 2471);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2377_power_per_foe_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
     
    const int per = args.int_count > 2 && args.int_args[2] > 0 ? args.int_args[2] : 30;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int drops = 0;
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(target, stat) < 0) {
            ++drops;
        }
    }
    if (drops > 0) {
        ctx->ws.skill_power_view[owner] += per * drops;
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2440_heal_or_switch_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
     
    const int heal_pct = args.int_count > 2 && args.int_args[2] > 0 ? args.int_args[2] : 100;
    const int lock_rounds = args.int_count > 3 && args.int_args[3] > 0 ? args.int_args[3] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int dealt = ctx->ws.raw_attack_damage[owner];
    if (dealt > 0) {
        if (g_core->heal_amount) {
            g_core->heal_amount(ctx, owner, dealt * heal_pct / 100);
        }
        return EffectResult::kOk;
    }
     
    ctx->rule_center_.grant_switch_lock(owner,  2440, target,
                                        lock_rounds, ctx->round_effect_start_round(owner, lock_rounds),
                                        EffectScope::ON_STAGE,
                                        ctx->round_effect_valid_id[target]);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1110_reversal_then_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int seal_counts = args.int_count > 2 && args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core->stat_boost_reversal
        && g_core->stat_boost_reversal(ctx, target) == StatReversalResult::REVERSED) {
        ctx->grant_skill_invalid(owner, target,  -1,  1110,
                                 SealKind::SEAL_ATTRIBUTE,  seal_counts,
                                  0,  false, EffectScope::ON_STAGE);
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2473_guixiao_on_ally_death(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core || !g_core->count_dead) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    constexpr int kOnceStampKey = 2473;
    if (self.on_stage_storage.count(kOnceStampKey)) {
        return EffectResult::kOk;    
    }
    const int dead = g_core->count_dead(ctx, owner, DeadScope::ALL);
    if (dead <= 0) {
        return EffectResult::kOk;    
    }
    self.on_stage_storage[kOnceStampKey] = 1;
    for (int i = 0; i < dead && i < bailuo::kGuixiaoKindCount; ++i)
        bailuo::acquire_kind_not_held(ctx, owner);
    return EffectResult::kOk;
}

 
SKILL_EFFECT(2470, effect_2470_self_reversal_else_clear);
SKILL_EFFECT(2471, effect_2471_chance_anomaly_else_break);
SKILL_EFFECT(2377, effect_2377_power_per_foe_drop);
SKILL_EFFECT(1110, effect_1110_reversal_then_seal);
SKILL_EFFECT(2473, effect_2473_guixiao_on_ally_death);

}   
