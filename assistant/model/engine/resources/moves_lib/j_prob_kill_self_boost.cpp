 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991591000;    

 
int j270_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j270_1591_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->force_hp_to_zero || !args.int_args
        || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int delta = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    if (j270_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*ctx, 1591, 0, self, opp, chance)) {
        ctx->plugin_storage[kAuditBase + self] = 0;
        all_stats_up(ctx, self, delta);    
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kAuditBase + self] = 1;
    (void)g_core->force_hp_to_zero(ctx, opp, self);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1591_prob_kill_self_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1591, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1591, args,
                     "1591 布局=[owner,target,概率,全属性增幅]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1
                         && owner != target,
                     1591, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1591, args, "概率须在 [0,100]");
    const std::vector<int> payload{owner, target, chance, delta};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1591, 0, owner, -1, EffectArgs(payload), &j270_1591_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1591;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1591, effect_1591_prob_kill_self_boost)
