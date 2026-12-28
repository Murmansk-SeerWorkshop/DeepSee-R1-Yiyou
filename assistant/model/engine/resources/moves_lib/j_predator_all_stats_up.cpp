 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_2057_predator_all_stats_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2057, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2057, args,
                     "2057 布局=[owner,target,amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 2057,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    const int delta = is_predator(ctx, opp) ? amount * 2 : amount;
    all_stats_up(ctx, owner, delta);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2057, effect_2057_predator_all_stats_up)
