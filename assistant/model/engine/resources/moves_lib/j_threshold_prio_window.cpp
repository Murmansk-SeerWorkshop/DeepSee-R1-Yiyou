 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
void j61_arm_gate(BattleContext* ctx, int effect_id, int self, std::vector<int> payload,
                  EffectFn probe) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, self, -1, EffectArgs(payload), probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
}

 
EffectResult j61_1029_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int threshold = a.int_args[2];
    const int rounds = a.int_args[3];
    const int prio = a.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || prio == 0) {
        return EffectResult::kOk;
    }
    if (c->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1029, rounds,
                                {owner, 1 - owner, prio}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
EffectResult j61_1223_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int threshold = a.int_args[2];
    const int rounds = a.int_args[3];
    const int prio = a.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || prio == 0) {
        return EffectResult::kOk;
    }
    if (c->resolvedDamage.final <= threshold) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1223, rounds,
                                {owner, 1 - owner, prio}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
EffectResult j61_878_first_strike_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->apply_anomaly_checked || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int anomaly = a.int_args[3];
    if (self < 0 || self > 1 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
     
    if (c->roundCount <= a.int_args[4]) {
        return EffectResult::kOk;
    }
     
     
    if (c->currentState != State::BATTLE_FIRST_AFTER_ACTION) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(c, 1 - self, anomaly, random_anomaly_duration(),
                                        self,  100, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1029_low_dmg_prio_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1029, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1029, args,
                     "1029 布局=[owner,target,threshold,rounds,prio]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1029, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[3] > 0, 1029, args, "需要 rounds>0");
    j61_arm_gate(ctx, 1029, owner,
                 std::vector<int>(args.int_args, args.int_args + args.int_count),
                 &j61_1029_probe);
    return EffectResult::kOk;
}

 
EffectResult effect_1223_high_dmg_prio_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1223, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1223, args,
                     "1223 布局=[owner,target,threshold,rounds,prio]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1223, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[3] > 0, 1223, args, "需要 rounds>0");
    j61_arm_gate(ctx, 1223, owner,
                 std::vector<int>(args.int_args, args.int_args + args.int_count),
                 &j61_1223_probe);
    return EffectResult::kOk;
}

 
 
EffectResult effect_878_first_strike_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 878, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 878, args,
                     "878 布局=[owner,target,rounds,anomaly]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     878, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 878, args, "需要 rounds>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 878, args, "异常码越界（≤43）");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(ctx, st, owner, 878, rounds,
                                    {owner, target, rounds, anomaly, ctx->roundCount},
                                    &j61_878_first_strike_tick);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1029, effect_1029_low_dmg_prio_window)
SKILL_EFFECT(1223, effect_1223_high_dmg_prio_window)
SKILL_EFFECT(878, effect_878_first_strike_window)
