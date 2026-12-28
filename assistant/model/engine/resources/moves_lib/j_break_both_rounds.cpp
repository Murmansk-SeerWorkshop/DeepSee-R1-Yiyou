 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j75_break_both_rounds(BattleContext* ctx, int owner, int opp) {
    if (!g_core || !g_core->break_round_effects) {
        return false;
    }
    const int prior_epoch = ctx->round_effect_valid_id[owner];
    const bool opp_broken =
        g_core->break_round_effects(ctx, opp) == BreakResult::SUCCESS;
    const bool self_broken =
        g_core->break_round_effects(ctx, owner) == BreakResult::SUCCESS;
     
     
    if (prior_epoch != ctx->round_effect_valid_id[owner]) {
        for (const auto& [key, node] : ctx->skills_effects.at(ctx->currentState, owner)) {
            if (node->valid_id_ == prior_epoch && node->isActionOneShot() &&
                node->getRegisteredRound() == ctx->roundCount)
                node->valid_id_ = ctx->round_effect_valid_id[owner];
        }
    }
    return opp_broken || self_broken;
}

 
void j75_apply_one(BattleContext* ctx, int actor, int target, int anomaly, int duration) {
    if (!g_core || !g_core->apply_anomaly_checked
        || !is_valid_abnormal_status_id(anomaly)) {
        return;
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, duration, actor,
                                         100, ChanceSource::Skill);
}

 
 
EffectResult effect_1414_break_both_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1414, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1414, args,
                     "1414 布局=[owner,target,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1414, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1414, args,
                     "需要 异常码 ∈ [0,43]");
    if (!j75_break_both_rounds(ctx, owner, opp)) {
        return EffectResult::kOk;    
    }
    const int duration = random_anomaly_duration();
    j75_apply_one(ctx, owner, opp, anomaly, duration);
    j75_apply_one(ctx, owner, owner, anomaly, duration);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1139_break_both_dual_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1139, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1139, args,
                     "1139 布局=[owner,target,回合,对手码,自身码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int a_opp = args.int_args[3];
    const int a_self = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1139, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1139, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(a_opp) && is_valid_abnormal_status_id(a_self),
                     1139, args, "需要 异常码 ∈ [0,43]");
    (void)j75_break_both_rounds(ctx, owner, opp);    
     
    j75_apply_one(ctx, owner, opp, a_opp, rounds);
    j75_apply_one(ctx, owner, owner, a_self, rounds);
     
    if (!g_core->has_active_anomaly(ctx,owner,a_self)) return EffectResult::kOk;
    auto& mem = ctx->getPet(owner).on_stage_storage;
    mem[11393886] = a_self;
    if (mem.contains(11393887)) return EffectResult::kOk;
    mem[11393887] = 1;
    auto st = State::BATTLE_ROUND_COMPLETION;
    Effect check(1139,0,owner,-1,EffectArgs(std::vector<int>{owner}),
        [](BattleContext* c,const EffectArgs& a) {
            int s = a.int_args[0];
            auto& m = c->getPet(s).on_stage_storage;
            if (!m.contains(11393886)) return EffectResult::kOk;
            int status = any_int_or(m.at(11393886));
            if (g_core->get_abnormal_status_end_round(c,s,status) <= c->roundCount+1) {
                m.erase(11393886);
                heal_max_hp_fraction(c,s,1);
            }
            return EffectResult::kOk;
        });
    auto ce = std::make_unique<ContinuousEffect>(check,st,owner,-1,ctx->roundCount);
    ctx->passive_effects.register_effect(st,owner,std::move(ce),ctx->round_effect_valid_id[owner]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1414, effect_1414_break_both_then_anomaly)
SKILL_EFFECT(1139, effect_1139_break_both_dual_anomaly)
