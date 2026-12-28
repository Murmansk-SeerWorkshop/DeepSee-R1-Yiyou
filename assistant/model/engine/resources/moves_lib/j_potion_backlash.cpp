 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_69_potion_backlash(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 69, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 69, args,
                     "69 布局=[owner,target,rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 69,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (rounds > 0) {
        (void)ctx->grant_potion_backlash( owner,  69,
                                          opp,  rounds);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(69, effect_69_potion_backlash)
