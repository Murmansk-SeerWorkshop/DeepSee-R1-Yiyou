 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kFullTalentPower = 180;

EffectResult effect_1470_full_talent_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1470, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1470, args,
                     "1470 零参数布局=[owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1470, args, "需要 owner ∈ {0,1}");
    ctx->ws.skill_power_view[owner] = kFullTalentPower;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1470, effect_1470_full_talent_power)
