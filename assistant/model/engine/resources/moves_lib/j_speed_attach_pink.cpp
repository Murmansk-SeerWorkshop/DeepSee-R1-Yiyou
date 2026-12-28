 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/numerical-properties.h>

namespace {

constexpr int k115ProbBase = 990115000;   
constexpr int k115PinkBase = 990115100;   

 
 
EffectResult effect_115_speed_attach_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 115, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 115, args,
                     "115 布局=[owner,target,概率,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int prob = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 115,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(prob > 0 && prob <= 100, 115, args, "需要 概率 ∈ (0,100]");
    EFFECT_ARG_GUARD(denom > 0, 115, args, "需要 分母 > 0");

     
    const int speed = ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPEED);
    const int pink = speed / denom;
    ctx->plugin_storage[k115ProbBase + owner] = prob;
    ctx->plugin_storage[k115PinkBase + owner] = pink;

    if (pink > 0 && roll_skill_percent(*ctx, 115, 0, owner, opp, prob)) {
        if (!g_core || !g_core->deal_pink_damage) {
            return EffectResult::kOk;
        }
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(115, effect_115_speed_attach_pink)
