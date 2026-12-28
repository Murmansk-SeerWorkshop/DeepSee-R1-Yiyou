 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_458_first_strike_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 458, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 458, args,
                     "458 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 458, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 458, args, "需要 pct > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    const int dealt = ctx->ws.raw_attack_damage[owner];
    if (dealt <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, dealt * pct / 100);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1185_selfcost_recoil(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1185, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1185, args,
                     "1185 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1185, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1185, args, "需要 分母 > 0");
    const int cost = ctx->getPet(owner).hp / denom;
    if (cost <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    g_core->deal_pink_damage(ctx, owner, cost, DamageKind::FIXED, owner);
    g_core->deal_pink_damage(ctx, opp, cost, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(458, effect_458_first_strike_heal)
SKILL_EFFECT(1185, effect_1185_selfcost_recoil)
