 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1639AuditBase = 991639100;    
constexpr int k1590AuditBase = 991590100;    

 
bool j251_has_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1639_boosted_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1639, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1639, args,
                     "1639 布局=[owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1639, args, "需要 owner/target ∈ {0,1}");
    if (!j251_has_boost(ctx, owner)) {
        ctx->plugin_storage[k1639AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1639AuditBase + owner] = 1;
    ctx->crit_happened[owner] = true;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_1590_low_hp_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1590, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1590, args,
                     "1590 布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1590, args, "需要 owner/target ∈ {0,1}");
    if (ctx->getPet(owner).hp >= ctx->getPet(target).hp) {
        ctx->plugin_storage[k1590AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1590AuditBase + owner] = 1;
    ctx->crit_happened[owner] = true;    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1639, effect_1639_boosted_crit)
SKILL_EFFECT(1590, effect_1590_low_hp_crit)
