#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult j161_1007_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core
        || !g_core->apply_anomaly_checked || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int down = args.int_args[4];
    (void)args.int_args[5];
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;    
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, down, self);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1007_attack_roll_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1007, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1007, args,
                     "1007 布局=[owner,target,rounds,chance,anomaly,down]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1007,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[5] > 0,
                     1007, args, "需要 回合/概率/降级 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1007, args,
                     "异常码越界（≤43）");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1007, args.int_args[2],
                              {self, opp, args.int_args[3], args.int_args[4],
                               args.int_args[5], 0},
                              &j161_1007_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult j161_771_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    (void)args.int_args[3];
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (!executed_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;
    }
    const int code = choose_skill_range(*ctx, 771, 0, self, opp, 0, 9);    
    (void)g_core->apply_anomaly_checked(ctx, opp, code, random_anomaly_duration(), self,
                                        chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_771_attack_roll_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 771, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 771, args,
                     "771 布局=[owner,target,rounds,chance]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 771,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0, 771, args,
                     "需要 回合/概率 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 771, args.int_args[2],
                              {self, opp, args.int_args[3], 0}, &j161_771_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1007, effect_1007_attack_roll_drop);
SKILL_EFFECT(771, effect_771_attack_roll_random_anomaly);
