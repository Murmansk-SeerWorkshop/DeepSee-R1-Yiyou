 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
constexpr int kSemanticToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
bool foe_has_any_anomaly(BattleContext* ctx, int opp) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, opp, id)) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_745_conditional_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 745, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 745, args,
                     "需要 [owner,target,六槽降级表(语义序)]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     745, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    const int scale = foe_has_any_anomaly(ctx, opp) ? 2 : 1;
    for (int i = 0; i < 6; ++i) {
        const int v = args.int_args[2 + i];
        if (v == 0) {
            continue;    
        }
        const int magnitude = (v < 0 ? -v : v) * scale;
        (void)g_core->stat_drop(ctx, opp, kSemanticToEngineSlot[i], magnitude, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_167_bonus_fixed_vs_dropped(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 167, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 167, args,
                     "需要 [owner,target,附加点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     167, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 167, args, "需要 附加点数 > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;    
}

}   

SKILL_EFFECT(745, effect_745_conditional_drop)
SKILL_EFFECT(167, effect_167_bonus_fixed_vs_dropped)
