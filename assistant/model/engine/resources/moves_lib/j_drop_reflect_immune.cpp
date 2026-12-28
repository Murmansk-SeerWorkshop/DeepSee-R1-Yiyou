 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1260_reflect_double_then_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1260, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1260, args,
                     "1260 布局=[owner,target,rounds]（args_num=1）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1260,
                     args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    bool landed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int depth = ctx->ability_levels[owner][i];
        if (depth >= 0) {
            continue;
        }
        if (g_core->stat_drop(ctx, opp, i, -2 * depth, owner) == StatDropResult::SUCCESS) {
            landed = true;
        }
    }
    if (!landed) {
        return EffectResult::kOk;    
    }
     
    if (rounds > 0) {
        ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                             0, rounds,  0,
                             false, EffectScope::ON_STAGE,
                             0,  1260);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1260, effect_1260_reflect_double_then_immune)
