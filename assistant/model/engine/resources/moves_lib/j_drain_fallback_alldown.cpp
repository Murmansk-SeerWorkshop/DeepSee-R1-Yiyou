 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
inline bool j120_drain_succeeded(BattleContext* ctx, int owner, int opp) {
    return g_core && g_core->transfer_stat_boosts
        && g_core->transfer_stat_boosts(ctx,  opp,  owner) > 0;
}

 
inline bool j120_has_no_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

 
void j120_all_stats_down(BattleContext* ctx, int owner, int opp, int n) {
    if (!g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, n, owner);
    }
}

 
 
EffectResult effect_1127_drain_or_alldown(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1127, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1127, args,
                     "1127 布局=[owner,target,全属性降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int all_down = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1127, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(all_down > 0, 1127, args, "需要 全属性降幅 > 0");
    (void)j120_drain_succeeded(ctx, owner, opp);    
    if (j120_has_no_stat_boost(ctx, opp)) {
        j120_all_stats_down(ctx, owner, opp, all_down);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1127, effect_1127_drain_or_alldown)
