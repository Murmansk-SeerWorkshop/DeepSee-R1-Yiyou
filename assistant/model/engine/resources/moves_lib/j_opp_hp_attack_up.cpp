 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
 
EffectResult effect_487_opp_hp_attack_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 487, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 487, args,
                     "487 布局=[owner,target,体力阈值,提升点]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     487, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && delta > 0, 487, args, "需要 阈值/提升点 > 0");
    if (ctx->getPet(opp).hp <= threshold) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->stat_change) {
        (void)g_core->stat_change(ctx, self,  0, delta);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(487, effect_487_opp_hp_attack_up)
