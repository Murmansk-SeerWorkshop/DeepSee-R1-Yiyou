#include <algorithm>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

 
 
EffectResult effect_1015_lower_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1015, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1015, args,
                     "1015 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1015, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1015, args, "需要 分母 > 0");
    if (ctx->getPet(owner).hp >= ctx->getPet(target).hp) {
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
 
EffectResult effect_896_double_reversal_self(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 896, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 896, args,
                     "896 零参布局=[owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 896, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[owner][i];
        if (lv < 0) {
             
             
            ctx->ability_levels[owner][i] = std::min(6, -2 * lv);
            ctx->ws.view_levels[owner][i] = ctx->ability_levels[owner][i];
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1015, effect_1015_lower_heal)
SKILL_EFFECT(896, effect_896_double_reversal_self)
