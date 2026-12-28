 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_1438_negative_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1438, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1438, args,
                     "1438 布局=[owner,target,rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1438,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (rounds <= 0) {
        return EffectResult::kOk;
    }
    bool has_drop = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ws.view_levels[opp][i] < 0) {
            has_drop = true;
            break;
        }
    }
    if (!has_drop) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    (void)g_core->seal_skill(ctx,  owner,  opp,  1438,
                              true,  false,  0,
                              rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1438, effect_1438_negative_seal_attribute)
