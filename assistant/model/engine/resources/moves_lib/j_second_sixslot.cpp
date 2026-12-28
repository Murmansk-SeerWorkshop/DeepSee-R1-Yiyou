 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

}   

 
 
EffectResult effect_483_second_sixslot_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 483, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 483, args,
                     "483 布局=[owner,target,六槽×6]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     483, args, "需要 owner/target ∈ {0,1}");
    if (!g_core) {
        return EffectResult::kOk;
    }
     
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    const int mult = (owner != first) ? 2 : 1;
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta == 0) {
            continue;
        }
        const int slot = kStatMap[i];
        if (delta < 0) {
            if (g_core->stat_drop) {
                (void)g_core->stat_drop(ctx, target, slot, -delta * mult, owner);
            }
        } else if (g_core->stat_change) {
            (void)g_core->stat_change(ctx, target, slot, delta * mult);
        }
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(483, effect_483_second_sixslot_drop)
