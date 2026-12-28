 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_858_negative_level_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 858, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 858, args,
                     "858 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 858,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    int sum = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = ctx->ws.view_levels[opp][i];
        if (level < 0) {
            sum += -level;    
        }
    }
    if (sum <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(sum * pct);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(858, effect_858_negative_level_amp)
