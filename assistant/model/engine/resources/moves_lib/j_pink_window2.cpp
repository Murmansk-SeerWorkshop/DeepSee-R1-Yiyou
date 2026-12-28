 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k853UsesBase = 990853000;    

 
 
EffectResult effect_853_escalating_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 853, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 853, args,
                     "853 布局=[owner,target,pct,步长,上限]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     853, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0 && step > 0 && cap > 0, 853, args,
                     "需要 pct/步长/上限 > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int uses_key = k853UsesBase + owner;
    const auto it = ctx->plugin_storage.find(uses_key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[uses_key] = uses;
    const int pct_t = std::min(pct + step * (uses - 1), cap);
    const int base = max_hp_of(ctx, owner)
                   + ctx->ws.battle_attrs[owner][NumericalPropertyIndex::SPEED];
    const int pink = base * pct_t / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(853, effect_853_escalating_pink)
