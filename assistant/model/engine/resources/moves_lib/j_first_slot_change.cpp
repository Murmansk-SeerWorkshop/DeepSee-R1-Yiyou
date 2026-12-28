 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

}   

 
 
EffectResult effect_122_first_slot_change(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 122, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 122, args,
                     "122 布局=[owner,target,slot,chance,delta]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slot = args.int_args[2];
    const int chance = args.int_args[3];
    const int delta = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     122, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 122, args,
                     "槽位越界");
    EFFECT_ARG_GUARD(chance > 0 && delta != 0, 122, args, "需要 chance>0 且 delta≠0");
    if (!g_core) {
        return EffectResult::kOk;
    }
     
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (owner != first || !roll_skill_percent(*ctx, 122, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    if (delta < 0) {
        if (g_core->stat_drop) {
            (void)g_core->stat_drop(ctx, target, slot, -delta, owner);
        }
    } else if (g_core->stat_change) {
        (void)g_core->stat_change(ctx, target, slot, delta);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(122, effect_122_first_slot_change)
