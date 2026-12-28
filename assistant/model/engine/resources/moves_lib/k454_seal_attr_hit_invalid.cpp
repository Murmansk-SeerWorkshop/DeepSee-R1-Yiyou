 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1838_cond_seal_attr_hit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1838, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1838, args,
                     "1838 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1838, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1838, args, "需要 回合 > 0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
    if (!ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    (void)g_core->seal_skill(ctx, owner, target,  1838,
                              true,  false,  0,
                              rounds,  true,
                              ctx->on_stage[owner], EffectScope::ON_STAGE,
                              true,  100,
                              false);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1838, effect_1838_cond_seal_attr_hit)
