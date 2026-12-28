#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1593_hp_combo_cap(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1593, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1593, args,
                     "1593 布局=[owner,target,lo,hi,cap]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int lo = args.int_args[2];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1593, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(lo > 0 && cap >= lo, 1593, args, "需要 lo ≥ 1 且 cap ≥ lo");
    if (ctx->getPet(owner).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
     
    ctx->ws.combo_view[owner] = choose_skill_range(*ctx, 1593, 0, owner, opp, lo, cap);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1593, effect_1593_hp_combo_cap)
