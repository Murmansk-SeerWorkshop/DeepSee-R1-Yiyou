 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991225200;    

 
bool has_any_stat_drop(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1225_drain_if_stat_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1225, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1225, args,
                     "1225 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1225, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1225, args, "需要 分母 > 0");
    if (!has_any_stat_drop(ctx, target)) {
        ctx->plugin_storage[kAuditBase + owner] = 0;
        return EffectResult::kOk;    
    }
    const int amount = max_hp_of(ctx, target) / denom;
    if (amount <= 0 || ctx->getPet(target).hp <= 0) {
        ctx->plugin_storage[kAuditBase + owner] = 0;
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kAuditBase + owner] = amount;
    if (g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx, owner, target, denom);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1225, effect_1225_drain_if_stat_drop)
