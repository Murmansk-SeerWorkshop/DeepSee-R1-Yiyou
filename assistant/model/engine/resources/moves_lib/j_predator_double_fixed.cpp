 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1309FixedAuditBase = 991309100;    

}   

 
 
EffectResult effect_1309_predator_double_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1309, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1309, args,
                     "1309 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1309,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 1309, args, "需要 固伤 > 0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
     
    const int dmg = is_predator(ctx, owner) ? amount * 2 : amount;
    ctx->plugin_storage[k1309FixedAuditBase + owner * 2] = dmg;
    (void)g_core->fixed_damage(ctx, opp, dmg);
    return EffectResult::kOk;
}

SKILL_EFFECT(1309, effect_1309_predator_double_fixed)
