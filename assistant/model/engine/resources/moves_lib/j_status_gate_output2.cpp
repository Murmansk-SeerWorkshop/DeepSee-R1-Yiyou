 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

 
inline bool j63_foe_dropped(const BattleContext* ctx, int target) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_431_drop_gate_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 431, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 431, args,
                     "431 零参布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     431, args, "需要 owner/target ∈ {0,1}");
    if (!j63_foe_dropped(ctx, target)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_133_burn_gate_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 133, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 133, args,
                     "133 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     133, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 133, args, "需要 固伤 > 0");
    if (!g_core || !g_core->has_active_anomaly || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, target, static_cast<int>(AbnormalStatusId::Burn))) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, target, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(431, effect_431_drop_gate_power_double)
SKILL_EFFECT(133, effect_133_burn_gate_fixed)
