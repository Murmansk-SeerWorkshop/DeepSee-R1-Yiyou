 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <memory>

namespace {

}   

 
 
EffectResult effect_1003_chance_fallback_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1003, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1003, args,
                     "1003 布局=[owner,target,chance,anomaly,all_down]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int all_down = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 1003, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && all_down > 0, 1003, args, "需要 概率/降幅 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1003, args, "异常码越界（≤43）");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, target, anomaly, random_anomaly_duration(), self, chance,
            ChanceSource::Skill);
        landed = anomaly_triggered(r);
    }
    if (landed) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, all_down, self);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_197_death_clear_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 197, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 197, args,
                     "197 布局=[owner,target]（零参补位）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 197, args, "owner 越界");
    if (!g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, self, ctx->roundCount,  0,
         true,
        [self](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->clear_stat_boosts) {
                return;
            }
            (void)g_core->clear_stat_boosts(c, 1 - self);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

SKILL_EFFECT(1003, effect_1003_chance_fallback_all_down)
SKILL_EFFECT(197, effect_197_death_clear_boosts)
