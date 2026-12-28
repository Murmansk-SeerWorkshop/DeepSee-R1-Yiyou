 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "feedback_reset.h"

namespace {

 
 
EffectResult effect_813_reflect_drops_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 813, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 813, args,
                     "813 布局=[owner,target]（0 参效果，装载器注入 owner/target）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 813,
                     args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    bool landed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int depth = ctx->ability_levels[owner][i];
        if (depth < 0) {
             
            landed |= g_core->stat_drop(ctx, opp, i, -2 * depth, owner) == StatDropResult::SUCCESS;
        }
    }
    if (landed) finish_drop_feedback(ctx, owner, true);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1030_reflect_drops_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1030, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1030, args,
                     "1030 布局=[owner,target,异常码]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1030,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1030, args,
                     "需要 异常码 ∈ [0,43]");
     
    bool landed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int depth = ctx->ability_levels[owner][i];
        if (depth >= 0 || !g_core || !g_core->stat_drop) {
            continue;
        }
        if (g_core->stat_drop(ctx, opp, i, -depth, owner) == StatDropResult::SUCCESS) {
            landed = true;
        }
    }
    if (!landed) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->apply_anomaly_checked) {
         
        (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                            owner,  100, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(813, effect_813_reflect_drops_double)
SKILL_EFFECT(1030, effect_1030_reflect_drops_anomaly)
