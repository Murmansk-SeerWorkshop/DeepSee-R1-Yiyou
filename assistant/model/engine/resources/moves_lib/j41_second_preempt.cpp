 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <any>

#include <abnormal-system/abnormal-types.h>

namespace {

 
int j41_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j41_1549_preempt_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int prio = a.int_args[2];
    if (self < 0 || self > 1 || prio <= 0) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(c, self)) {
        return EffectResult::kOk;    
    }
    c->ws.preemptive_level[self] += prio;
    return EffectResult::kOk;
}

 
EffectResult j41_1549_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int prio = a.int_args[2];
    if (self < 0 || self > 1 || prio <= 0) {
        return EffectResult::kOk;
    }
    const int acting = j41_bucket_acting_side(c);
    if (acting != self) {
        return EffectResult::kOk;
    }
     
    const int first = c->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (acting == first) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, self, 1549,
                                 1, {self, 1 - self, prio},
                                &j41_1549_preempt_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1549_second_preempt_next(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1549, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1549, args,
                     "布局=[owner,target,prio]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1549, args, "owner 越界");
    EFFECT_ARG_GUARD(args.int_args[2] > 0, 1549, args, "需要 prio>0");
    const std::vector<int> payload(args.int_args, args.int_args + 3);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1549, 0, self, -1, EffectArgs(payload), &j41_1549_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1549;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_662_immune_lethal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 662, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 662, args,
                     "布局=[owner,target,rounds]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 662, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 662, args, "需要 rounds>0");
    ctx->grant_immunity(self, ImmunityType::INSTANT_KILL, coverage_all(),
                         0, rounds,  662,
                         false, EffectScope::ON_STAGE,
                         0,  662);
    return EffectResult::kOk;
}

 
EffectResult effect_648_miss_punish(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 648, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 648, args,
                     "布局=[owner,target,anomaly]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 648, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 648, args, "异常码越界");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const int handle_key = 990119001 + self;
    const int old = ctx->plugin_storage.count(handle_key)
                        ? any_int_or(ctx->plugin_storage[handle_key])
                        : 0;
    if (old > 0) {
        ctx->event_center_.remove_watcher(old);
    }
    auto fired = std::make_shared<bool>(false);
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, self, ctx->roundCount,  0,
         false,
        [self, opp, anomaly, fired](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked || *fired) {
                return;
            }
            if (ev.actor != opp) {
                return;    
            }
             
            if (!executed_skill_this_round(c, opp) || !executed_skill_is_attack(c, opp)) {
                return;
            }
            *fired = true;
            (void)g_core->apply_anomaly_checked(c, opp, anomaly,
                                                random_anomaly_duration(), self, 100,
                                                ChanceSource::Skill);
        },
        WatcherScope::TEAM);
    ctx->plugin_storage[handle_key] = watcher_id;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1549, effect_1549_second_preempt_next)
SKILL_EFFECT(662, effect_662_immune_lethal_window)
SKILL_EFFECT(648, effect_648_miss_punish)
