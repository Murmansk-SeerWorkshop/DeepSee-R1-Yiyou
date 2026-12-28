 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
bool j54_has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

bool j54_has_any_stat_up(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_628_cond_lifesteal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 628, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 628, args,
                     "布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 628, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(pct > 0, 628, args, "需要 pct>0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (!j54_has_any_stat_drop(ctx, target)) {
        return EffectResult::kOk;    
    }
    const int dealt = ctx->ws.raw_attack_damage[self];
    if (dealt > 0) {
        (void)g_core->heal_amount(ctx, self, dealt * pct / 100);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_963_cond_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 963, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 963, args,
                     "布局=[owner,target,denom]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 963, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(denom > 0, 963, args, "需要 denom>0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    if (!j54_has_any_stat_up(ctx, self)) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(ctx, self, target, denom);
    return EffectResult::kOk;
}

 
EffectResult effect_977_lowhp_double_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 977, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 977, args,
                     "布局=[owner,target,denom,thresh_denom]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int thresh_denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 977, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(denom > 0 && thresh_denom > 0, 977, args, "需要 两分母 > 0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
     
    const bool low_hp = 1LL * ctx->getPet(self).hp * thresh_denom < max_hp_of(ctx, self);
    const int amount = int((low_hp ? 2LL : 1LL) * max_hp_of(ctx,target) / denom);
    absorb_hp::take(ctx, self, target, amount, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(628, effect_628_cond_lifesteal)
SKILL_EFFECT(963, effect_963_cond_drain)
SKILL_EFFECT(977, effect_977_lowhp_double_drain)
