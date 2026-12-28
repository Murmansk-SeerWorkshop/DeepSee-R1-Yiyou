#include "limited_skill.h"
#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "foe_bound.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult j160_1118_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core
        || !g_core->stat_drop || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];        
    const int opp = args.int_args[1];         
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int down = args.int_args[4];
    (void)self;
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_is_attack(ctx, opp)) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(ctx, opp, i, down, 1 - opp);    
        }
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                        1 - opp, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_1118_opp_action_branch_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1118, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1118, args,
                     "1118 布局=[owner,target,rounds,chance,anomaly,down]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1118,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[5] > 0,
                     1118, args, "需要 回合/概率/降级 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1118, args,
                     "异常码越界（≤43）");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
         
        foe_bound::round(ctx, self, st, 1118, args.int_args[2],
                              ctx->round_effect_start_round(self, args.int_args[2]),
                              {self, opp, args.int_args[3], args.int_args[4],
                               args.int_args[5], 0},
                              &j160_1118_tick);
    }
    return EffectResult::kOk;
}

 
void j160_random_anomalies(BattleContext* ctx, int target, int actor, int n) {
    if (!g_core || !g_core->apply_anomaly_checked || n <= 0) {
        return;
    }
    int picked[10] = {};
    int count = 0;
    int guard = 0;
    while (count < n && guard < 200) {    
        ++guard;
        const int code = choose_skill_range(*ctx, 1089, 0, actor, target, 0, 9);
        if (picked[code]) {
            continue;
        }
        picked[code] = 1;
        ++count;
        (void)g_core->apply_anomaly_checked(ctx, target, code, random_anomaly_duration(),
                                            actor, 100, ChanceSource::Skill);
    }
}

 
EffectResult j160_1089_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
     
    if (ctx->watcher_valid_id[self] != args.int_args[3] ||
        ctx->getPet(self).hp <= 0 || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const int kinds = args.int_args[2];
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (!executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    j160_random_anomalies(ctx, opp, self, kinds);
    return EffectResult::kOk;
}

 
EffectResult effect_1089_opp_attack_random_anomalies(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1089, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1089, args,
                     "1089 布局=[owner,target,rounds,kinds]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1089,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[3] <= 10,
                     1089, args, "需要 回合 > 0 且 种数 ∈ [1,10]");
     
     
    const int rounds = args.int_args[2];
    const int start = ctx->round_effect_start_round(self, rounds);
     
    ctx->rule_center_.grant_carrier(self, 1089, rounds, start, EffectScope::ON_STAGE,
                                    ctx->round_effect_valid_id[self]);
    limited_skill::watch(ctx, self, 1089, EventType::EVENT_SKILL_USED, WatcherScope::ON_STAGE, 0,
        [self, opp, start, kinds = args.int_args[3]](BattleContext* c, const BattleEvent& ev) {
            if (c->roundCount < start) return false;
            if (!c->rule_center_.has_carrier(self, 1089, c->roundCount)) return true;
            if (ev.actor != opp) return false;
             
             
            const State st = c->is_second_mover(opp) ? State::BATTLE_SECOND_AFTER_ACTION
                                                    : State::BATTLE_FIRST_AFTER_ACTION;
            Effect e(1089, 0, opp, 0, EffectArgs(std::vector<int>{
                self, opp, kinds, c->watcher_valid_id[self]}), &j160_1089_tick);
            auto task = std::make_unique<ContinuousEffect>(e, st, opp, 1, c->roundCount);
            task->source_id_ = 1089;
            task->once_ = true;
            c->register_skill_effect(st, opp, std::move(task));
            return false;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1118, effect_1118_opp_action_branch_window);
SKILL_EFFECT(1089, effect_1089_opp_attack_random_anomalies);
