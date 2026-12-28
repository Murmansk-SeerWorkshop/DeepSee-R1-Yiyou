 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "foe_recovery.h"

namespace {

 
 
EffectResult effect_1295_first_anomaly_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1295, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1295, args,
                     "1295 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1295, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1295, args, "需要 回合 > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    const int epoch = ctx->round_effect_valid_id[owner];
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         1295,  false, EffectScope::ON_STAGE,
                         0,  1295,
                         ImmunityTier::Modern,
                        [owner, epoch](const BattleContext* c, int) {
                            return c->round_effect_valid_id[owner] == epoch;
                        });
    ctx->rule_center_.grant_reflect(owner,  -1,  1295,
                                     owner,  rounds);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2116_first_heal_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2116, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2116, args,
                     "2116 布局=[owner,target,回合,减疗%]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2116, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0 && pct <= 100, 2116, args,
                     "需要 回合>0 且 减疗%∈[0,100]");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    if (pct > 0) {
        foe_bound::reduce_recovery(ctx, opp, 2116, rounds, pct);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1295, effect_1295_first_anomaly_reflect)
SKILL_EFFECT(2116, effect_2116_first_heal_reduce)
