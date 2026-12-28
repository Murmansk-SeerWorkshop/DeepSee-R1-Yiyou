 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

EffectResult effect_430_dispel_boost_stat_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 430, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 430, args, "需要 [owner,target,slot,levels]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slot = args.int_args[2];
    const int levels = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 430, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 430, args,
                     "等级槽越界（0攻 1特攻 2防 3特防 4速 5命中）");
    if (!g_core || !g_core->clear_stat_boosts || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, owner, slot, levels);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(430, effect_430_dispel_boost_stat_up);
