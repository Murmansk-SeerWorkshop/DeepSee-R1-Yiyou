 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
int count_boost_kinds_j182(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

EffectResult effect_1227_boost_cond_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1227, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 1227, args, "需要 [owner,target,pct,anomaly]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1227, args,
                     "owner/target 越界");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (count_boost_kinds_j182(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    int effective = pct;
    if (acting_side_is_first(ctx)) {
        effective = std::min(100, pct * 2);    
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, effective, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1227, effect_1227_boost_cond_anomaly);
