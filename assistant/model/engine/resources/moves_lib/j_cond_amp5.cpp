 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
inline int j51_count_boost_kinds(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
EffectResult effect_1103_boost_gate_amp_extra(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1103, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1103, args,
                     "1103 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1103, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1103, args, "需要 pct > 0");
    if (j51_count_boost_kinds(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
     
    EffectArgs tick_args(std::vector<int>{owner, target, pct});
    (void)effect_set_damage_amp_extra(ctx, tick_args);
    return EffectResult::kOk;
}

 
 
EffectResult effect_413_boost_gate_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 413, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 413, args,
                     "413 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     413, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 413, args, "需要 固伤 > 0");
    if (j51_count_boost_kinds(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, fixed);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1103, effect_1103_boost_gate_amp_extra)
SKILL_EFFECT(413, effect_413_boost_gate_fixed)
