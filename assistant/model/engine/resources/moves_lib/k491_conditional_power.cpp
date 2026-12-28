 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include <numerical-calculation/calculation.h>

namespace {

EffectResult effect_2204_conditional_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2204, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2204, args,
                     "2204 布局=[owner,target,减少%,提升%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int reduction = args.int_args[2];
    const int increase = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 2204, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(reduction >= 0 && reduction <= 100 && increase >= 0
                         && increase <= std::numeric_limits<int>::max() - 100,
                     2204, args, "需要 减少%∈[0,100]、提升%非负且可安全加100");
    if (!executed_skill_is_attack(ctx, owner) || !g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value < 0) {
        return EffectResult::kOk;   
    }
    bool abnormal = false;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            abnormal = true;
            break;
        }
    }
    const int delta = abnormal ? increase : -reduction;
    view = checked_pct_mul(view.value, delta, "effect_2204");
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2204, effect_2204_conditional_power)
