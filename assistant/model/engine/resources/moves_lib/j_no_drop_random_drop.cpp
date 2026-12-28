#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_1417_no_drop_random_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1417, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1417, args,
                     "1417 布局=[owner,target,count,amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1417,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (count <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ws.view_levels[opp][i] < 0) {
            return EffectResult::kOk;
        }
    }
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    std::vector<int> pool;
    pool.reserve(BattleContext::kAbilityLevelSlotCount);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        pool.push_back(i);
    }
    for (int k = 0; k < count && !pool.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 1417, 0, owner, opp, 0, static_cast<int>(pool.size()) - 1);
        const int stat = pool[static_cast<std::size_t>(pick)];
        pool.erase(pool.begin() + pick);
        (void)g_core->stat_drop(ctx, opp, stat, amount, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1417, effect_1417_no_drop_random_drop)
