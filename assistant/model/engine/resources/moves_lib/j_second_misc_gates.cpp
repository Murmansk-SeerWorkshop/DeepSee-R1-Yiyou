 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
int j145_bucket_side(const BattleContext* ctx) {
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

 
EffectResult j145_1736_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int extra = args.int_args[2];
    if (!ctx->is_second_mover(self)) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;    
    }
    const int slot = ctx->roundChoice[opp][1];
    if (slot < 0 || slot >= 5) {
        return EffectResult::kOk;
    }
    Skills& sk = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].skills[slot];
    if (sk.pp >= 0) {
        sk.pp = std::max(0, sk.pp - extra);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1736_second_extra_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1736, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1736, args,
                     "1736 布局=[owner,target,extra]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int extra = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1736,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(extra > 0, 1736, args, "需要 extra > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1736,  1, {self, opp, extra},
                              &j145_1736_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult j145_1201_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
EffectResult effect_1201_first_roll_preempt_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1201, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1201, args,
                     "1201 布局=[owner,target,chance,anomaly,rounds,preempt]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    const int preempt = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1201,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && rounds > 0 && preempt > 0, 1201, args,
                     "需要 概率/回合/先制 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1201, args, "异常码越界（≤43）");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) return EffectResult::kOk;
    if (anomaly_triggered(g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill))) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1201, rounds,
                                {owner, preempt}, &j145_1201_tick);
    return EffectResult::kOk;
}

 
EffectResult j145_1318_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->force_hp_to_zero || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int drop = args.int_args[3];
    const int arm_round = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || arm_round != ctx->roundCount || j145_bucket_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].hp <= 0) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 1318, 1, owner, opp, chance)) {
        (void)g_core->force_hp_to_zero(ctx, opp, owner);
        if (ctx->getPet(opp).hp <= 0) return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, drop, owner);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1318_chance_kill_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1318, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1318, args,
                     "1318 布局=[owner,target,chance,drop]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int drop = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1318,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && chance <= 100 && drop > 0, 1318, args,
                     "需要 概率 ∈ (0,100] 且 降级 > 0");
    const std::vector<int> payload{owner, opp, chance, drop, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1318, 0, owner, -1, EffectArgs(payload), &j145_1318_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1318;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1736, effect_1736_second_extra_pp);
SKILL_EFFECT(1201, effect_1201_first_roll_preempt_fallback);
SKILL_EFFECT(1318, effect_1318_chance_kill_drop);
