 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
int j142_kind_count(const BattleContext* ctx, int owner, bool negative) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (negative ? ctx->ability_levels[owner][i] < 0
                     : ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
EffectResult effect_1108_state_count_combo(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1108, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1108, args,
                     "1108 布局=[owner,target,自身步长,对手步长]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int step_self = args.int_args[2];
    const int step_opp = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1108,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(step_self > 0 && step_opp > 0, 1108, args, "需要 步长 > 0");
     
    const int extra = j142_kind_count(ctx, owner,  false) * step_self
                    + j142_kind_count(ctx, opp,  true) * step_opp;
    ctx->ws.combo_count_resolver[owner] = [total = 1 + extra](BattleContext*) {
        return total;
    };
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1108, effect_1108_state_count_combo);
