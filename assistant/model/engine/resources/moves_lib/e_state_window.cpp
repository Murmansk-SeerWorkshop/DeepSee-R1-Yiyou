 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_469_attr_use_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (self < 0 || self > 1 || rounds <= 0 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, self, ctx->roundCount, rounds,  false,
        [self, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly) {
                return;
            }
             
            if (ev.target != self || !ev.used_attribute) {
                return;
            }
            const int user = ev.actor;
            if (user < 0 || user > 1) {
                return;
            }
            if (roll_skill_percent(*c, 469, 0, self, user, chance)) {
                (void)g_core->apply_anomaly(c, user, anomaly, random_anomaly_duration(), self);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_573_boost_lost_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int dur = args.int_args[5];
    if (self < 0 || self > 1 || rounds <= 0 || dur <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount, rounds,  false,
        [self, chance, anomaly, dur](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly) {
                return;
            }
             
            if (ev.target != self || ev.stat_loss_kind < 0) {
                return;
            }
            if (roll_skill_percent(*c, 573, 0, self, 1 - self, chance)) {
                (void)g_core->apply_anomaly(c, 1 - self, anomaly, dur, self);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_477_hit_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 9 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    static constexpr int kSemanticToSlot[6] = {0, 2, 1, 3, 4, 5};
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, ctx->roundCount, rounds,  false,
        [self, drops = std::vector<int>{args.int_args[3], args.int_args[4], args.int_args[5],
                                        args.int_args[6], args.int_args[7], args.int_args[8]}](
            BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->stat_drop) {
                return;
            }
            if (ev.target != self) {
                return;
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1) {
                return;
            }
            for (int i = 0; i < 6; ++i) {
                if (drops[i] < 0) {
                    (void)g_core->stat_drop(c, attacker, kSemanticToSlot[i], -drops[i], self);
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(469, effect_469_attr_use_window)
SKILL_EFFECT(573, effect_573_boost_lost_window)
SKILL_EFFECT(477, effect_477_hit_drop)
