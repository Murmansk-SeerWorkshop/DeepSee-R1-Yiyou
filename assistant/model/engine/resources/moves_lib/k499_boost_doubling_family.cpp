 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
constexpr int kOfficialToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
bool k499_opp_any_positive(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
bool k499_opp_any_negative(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
 
int k499_apply_level_delta(BattleContext* ctx, int target, int engine_slot, int delta,
                           int actor) {
    if (delta == 0) {
        return -1;
    }
    if (delta < 0) {
        if (g_core && g_core->stat_drop) {
            return static_cast<int>(g_core->stat_drop(ctx, target, engine_slot, -delta, actor));
        }
        return -1;
    }
    if (g_core && g_core->stat_change) {
        return static_cast<int>(g_core->stat_change(ctx, target, engine_slot, delta));
    }
    return -1;
}

 
 
EffectResult k499_execute_doubling_boost(BattleContext* ctx, const EffectArgs& args,
                                         int effect_id, bool (*gate)(const BattleContext*, int)) {
    EFFECT_ARG_GUARD(ctx != nullptr, effect_id, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, effect_id, args,
                     "布局=[owner,opp,官方序攻,防,特攻,特防,速,命中]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     effect_id, args, "需要 owner/opp ∈ {0,1}");
    if (!g_core || (!g_core->stat_change && !g_core->stat_drop)) {
        return EffectResult::kOk;
    }

     
    const bool open = gate(ctx, opp);
    const int factor = open ? 2 : 1;    
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i] * factor;
        const int engine_slot = kOfficialToEngineSlot[i];
        (void)k499_apply_level_delta(ctx, self, engine_slot, delta, self);
    }
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_537_opp_boost_doubling_boost(BattleContext* ctx, const EffectArgs& args) {
    return k499_execute_doubling_boost(ctx, args, 537, &k499_opp_any_positive);
}

 
 
EffectResult effect_653_opp_drop_doubling_boost(BattleContext* ctx, const EffectArgs& args) {
    return k499_execute_doubling_boost(ctx, args, 653, &k499_opp_any_negative);
}

 
SKILL_EFFECT(537, effect_537_opp_boost_doubling_boost)
SKILL_EFFECT(653, effect_653_opp_drop_doubling_boost)
