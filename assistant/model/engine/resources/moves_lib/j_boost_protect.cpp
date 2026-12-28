 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_1683_boost_protect_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1683, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1683, args,
                     "布局=[owner,target,rounds]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1683, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 1683, args, "需要 rounds>0");
     
    ctx->rule_center_.grant_carrier(self, 1683, rounds, ctx->round_effect_start_round(self, rounds),
                                    EffectScope::ON_STAGE, ctx->round_effect_valid_id[self]);
    auto valid = [self, epoch = ctx->round_effect_valid_id[self]](const BattleContext* c, int) {
        return c->round_effect_valid_id[self] == epoch;
    };
    ctx->grant_immunity(self, ImmunityType::STAT_CLEAR, coverage_all(),
                         0, rounds,  1683,
                         false, EffectScope::ON_STAGE,
                         0,  1683, ImmunityTier::Modern, valid);
    ctx->grant_immunity(self, ImmunityType::STAT_BOOST, coverage_all(),
                         0, rounds,  1683,
                         false, EffectScope::ON_STAGE,
                         0,  1683, ImmunityTier::Modern, valid);
    return EffectResult::kOk;
}

 
EffectResult effect_1860_no_boost_preempt_hit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1860, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1860, args,
                     "布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1860, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            return EffectResult::kOk;    
        }
    }
    ctx->ws.preemptive_level[self] += 1;
    ctx->ws.must_hit_grant[self] = true;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1683, effect_1683_boost_protect_window)
SKILL_EFFECT(1860, effect_1860_no_boost_preempt_hit)
