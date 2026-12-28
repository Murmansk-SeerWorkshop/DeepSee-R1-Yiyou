 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_972_lowhp_first_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 972, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 972, args,
                     "972 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     972, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(counts > 0, 972, args, "需要 次数 > 0");
     
    if (ctx->getPet(self).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::DAMAGE, coverage_all(),  0,
                         0,  972,
                         false, EffectScope::ON_STAGE,
                         counts,  972);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(972, effect_972_lowhp_first_immune)
