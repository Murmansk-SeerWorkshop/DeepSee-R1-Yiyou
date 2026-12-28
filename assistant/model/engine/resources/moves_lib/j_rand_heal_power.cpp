#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1132_rand_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1132, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1132, args,
                     "1132 布局=[owner,target,lo1,hi1,lo2,hi2]");
    const int owner = args.int_args[0];
    const int lo1 = args.int_args[2];
    const int hi1 = args.int_args[3];
    const int lo2 = args.int_args[4];
    const int hi2 = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1132, args, "需要 owner ∈ {0,1}");
     
    EFFECT_ARG_GUARD(lo1 >= 0 && hi1 >= lo1 && lo2 >= 0 && hi2 >= lo2, 1132, args,
                     "需要 0 ≤ 下限 ≤ 上限");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    bool boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            boosted = true;
            break;
        }
    }
    const int lo = boosted ? lo1 : lo2;
    const int hi = boosted ? hi1 : hi2;
    const int amount = choose_skill_range(*ctx, 1132, 1, owner, owner, lo, hi);
    (void)g_core->heal_amount(ctx, owner, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1132, effect_1132_rand_heal)
