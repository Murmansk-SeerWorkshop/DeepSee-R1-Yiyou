 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult j164_74_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int arm_round = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1
        || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    if (ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].hp <= 0) {
        return EffectResult::kOk;    
    }
    const std::vector<int> pool{static_cast<int>(AbnormalStatusId::Poison),
                                static_cast<int>(AbnormalStatusId::Burn),
                                static_cast<int>(AbnormalStatusId::Frostbite)};
    (void)g_core->attach_random_anomalies(ctx, opp, pool,  1,
                                           30, self,
                                          ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_74_hit_random_trio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 74, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 74, args,
                     "74 布局=[owner,target]（零参效果）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 74,
                     args, "需要 owner/target ∈ {0,1}");
    const std::vector<int> payload{self, opp, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(74, 0, self, -1, EffectArgs(payload), &j164_74_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 74;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(74, effect_74_hit_random_trio);
