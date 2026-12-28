 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
constexpr int kSemanticToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
EffectResult effect_538_purge_then_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 538, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 538, args,
                     "538 布局=[owner,target,攻,防,特攻,特防,速,命中]（int_count>=8）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 538,
                     args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->clear_stat_boosts || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    for (int i = 0; i < 6; ++i) {
        const int levels = args.int_args[2 + i];
        if (levels > 0) {
            (void)g_core->stat_change(ctx, owner, kSemanticToEngineSlot[i], levels);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_548_purge_then_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 548, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 548, args,
                     "548 布局=[owner,target,恢复点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 548,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 548, args, "需要 恢复点数 > 0");
    if (!g_core || !g_core->clear_stat_boosts || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(538, effect_538_purge_then_boost);
SKILL_EFFECT(548, effect_548_purge_then_heal);
