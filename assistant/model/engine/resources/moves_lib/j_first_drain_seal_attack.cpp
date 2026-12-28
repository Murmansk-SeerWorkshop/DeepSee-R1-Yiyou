 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1867AuditBase = 990186700;    

 
 
EffectResult effect_1867_first_drain_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1867, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1867, args,
                     "1867 布局=[owner,target,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1867, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1867, args, "需要 分母 > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    const int amount = max_hp_of(ctx, opp) / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1867AuditBase + self] = amount;
    if (g_core && g_core->drain_hp) {
         
        (void)g_core->drain_hp(ctx, self, opp, denom);
    }
     
    ctx->rule_center_.grant_carrier(opp, 1867, 1, ctx->roundCount, EffectScope::ON_STAGE,
                                    ctx->round_effect_valid_id[opp]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1867, effect_1867_first_drain_seal_attack)
