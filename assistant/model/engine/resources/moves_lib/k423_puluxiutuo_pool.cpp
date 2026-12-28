 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k1946HeldAudit   = 1019460001;    
constexpr int k1946PctAudit    = 1019460002;    
constexpr int k1947HeldAudit   = 1019470001;    
constexpr int k1947AmountAudit = 1019470002;    
constexpr int k1947ResultAudit = 1019470003;    

 
constexpr int kHuiNengBase = 4696000;    
constexpr int kShiNengBase = 4696010;    

 
bool k423_marker_held(const BattleContext* ctx, int base, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const auto it = ctx->plugin_storage.find(base + side);
    if (it == ctx->plugin_storage.end()) {
        return false;
    }
    const int expiry = any_int_or(it->second, 0);
    return expiry > 0 && expiry >= ctx->roundCount;
}

 
EffectResult effect_1946_power_amp_marker_gate(BattleContext* ctx,
                                               const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1946, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1946, args,
                     "1946 布局=[owner,target,威力提升%]");
    const int owner = args.int_args[0];
    const int base_pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1946, args, "需要 owner∈{0,1}");
    EFFECT_ARG_GUARD(base_pct > 0, 1946, args, "需要 提升%>0");
    const bool held = k423_marker_held(ctx, kHuiNengBase, owner);
    const int pct = held ? base_pct : base_pct * 2;    
    auto& view = ctx->ws.skill_power_view[owner];
    view = view * (100 + pct) / 100;
    ctx->plugin_storage[k1946HeldAudit + owner] = held ? 1 : 0;
    ctx->plugin_storage[k1946PctAudit + owner] = pct;
    return EffectResult::kOk;
}

 
EffectResult effect_1947_fixed_damage_marker_gate(BattleContext* ctx,
                                                  const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1947, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1947, args,
                     "1947 布局=[owner,target,固定伤害点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base_fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     1947, args, "需要 owner/target ∈ {0,1} 且互异");
    EFFECT_ARG_GUARD(base_fixed > 0, 1947, args, "需要 固伤>0");
    const bool held = k423_marker_held(ctx, kShiNengBase, opp);
    const int amount = held ? base_fixed : base_fixed * 2;    
    ctx->plugin_storage[k1947HeldAudit + owner] = held ? 1 : 0;
    ctx->plugin_storage[k1947AmountAudit + owner] = amount;
    if (g_core && g_core->fixed_damage) {
        const FixedDamageResult r = g_core->fixed_damage(ctx, opp, amount);
        ctx->plugin_storage[k1947ResultAudit + owner] = static_cast<int>(r);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1946, effect_1946_power_amp_marker_gate)
SKILL_EFFECT(1947, effect_1947_fixed_damage_marker_gate)
