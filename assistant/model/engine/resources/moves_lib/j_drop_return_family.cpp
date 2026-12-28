 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_706_return_drops(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 706, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 706, args,
                     "706 布局=[owner,target,倍数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int mult = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     706, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(mult > 0, 706, args, "需要 倍数 > 0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        const int level = ctx->ability_levels[owner][slot];
        if (level < 0) {
             
            (void)g_core->stat_drop(ctx, opp, slot, -level * mult, owner);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(706, effect_706_return_drops)
