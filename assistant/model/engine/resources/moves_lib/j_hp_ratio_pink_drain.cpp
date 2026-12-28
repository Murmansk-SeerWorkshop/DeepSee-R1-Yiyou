 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1136AuditBase = 990113600;    
constexpr int k1137AuditBase = 990113700;    

 
 
EffectResult effect_1136_hp_ratio_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1136, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1136, args,
                     "1136 布局=[owner,target,门分母,粉伤分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int gate_denom = args.int_args[2];
    const int pink_denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1136, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(gate_denom > 0 && pink_denom > 0, 1136, args, "需要 分母 > 0");
    const int cur = ctx->getPet(owner).hp;
    if (cur <= max_hp_of(ctx, owner) / gate_denom) {
        return EffectResult::kOk;    
    }
    const int pink = cur / pink_denom;
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1136AuditBase + owner] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1137_low_hp_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1137, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1137, args,
                     "1137 布局=[owner,target,门分母,吸取分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int gate_denom = args.int_args[2];
    const int drain_denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1137, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(gate_denom > 0 && drain_denom > 0, 1137, args, "需要 分母 > 0");
     
    if (1LL * ctx->getPet(owner).hp * gate_denom >= max_hp_of(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k1137AuditBase + owner] = max_hp_of(ctx, target) / drain_denom;
    if (g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx, owner, target, drain_denom);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1136, effect_1136_hp_ratio_pink)
SKILL_EFFECT(1137, effect_1137_low_hp_drain)
