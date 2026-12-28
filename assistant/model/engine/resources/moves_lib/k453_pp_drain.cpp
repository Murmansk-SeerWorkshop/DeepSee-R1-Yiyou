 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_2564_pp_drain_all(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2564, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2564, args,
                     "2564 布局=[owner,target,点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int drain = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2564, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(drain > 0, 2564, args, "需要 点数 > 0");
    if (g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, drain);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2564, effect_2564_pp_drain_all)
