 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_530_low_hp_full_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 530, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 530, args,
                     "530 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 530, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0, 530, args, "需要 分母 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, owner);
    const int hp = ctx->getPet(owner).hp;
    if (hp >= max_hp / denom) {
        return EffectResult::kOk;    
    }
    if (hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, max_hp - hp);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(530, effect_530_low_hp_full_heal)
