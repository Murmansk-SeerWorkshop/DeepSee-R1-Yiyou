 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1774Audit = 1017740001;    

}   

 
 
EffectResult effect_1774_cond_prio_vs_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1774, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1774, args,
                     "1774 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1774, args, "需要 owner/target ∈ {0,1} 且互异");
    if (!selected_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 1;    
    ctx->plugin_storage[k1774Audit + self] = 1;
    return EffectResult::kOk;
}

 
SKILL_EFFECT(1774, effect_1774_cond_prio_vs_attack)
