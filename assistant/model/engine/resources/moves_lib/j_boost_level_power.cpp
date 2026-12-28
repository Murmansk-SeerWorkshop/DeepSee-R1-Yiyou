 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>

namespace {

constexpr int k1678AuditBase = 991678100;    
constexpr int k1857AuditBase = 991857100;    

 
 
EffectResult effect_1678_def_spdef_boost_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1678, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1678, args,
                     "1678 布局=[owner,target,系数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int coef = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1678, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(coef > 0, 1678, args, "需要 系数 > 0");

     
    const int def_levels = std::max(0, ctx->ability_levels[owner][2]);
    const int spdef_levels = std::max(0, ctx->ability_levels[owner][3]);
    const int amount = (def_levels + spdef_levels) * coef;
    ctx->plugin_storage[k1678AuditBase + owner] = amount;
    if (amount > 0 && g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1857_pp_gate_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1857, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1857, args,
                     "1857 布局=[owner,target,pct,阈值]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1857, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0, 1857, args, "需要 阈值 > 0");

     
    bool low_pp = false;
    for (const Skills& s : ctx->getPet(target).skills) {
        if (s.id > 0 && s.pp >= 0 && s.pp < threshold) {
            low_pp = true;
            break;
        }
    }
    const int effective_pct = low_pp ? pct * 2 : pct;
    ctx->plugin_storage[k1857AuditBase + owner] = (low_pp ? 1000 : 0) + effective_pct;
    const int view = ctx->ws.skill_power_view[owner];
    if (view > 0 && effective_pct != 0) {
        ctx->ws.skill_power_view[owner] = view + view * effective_pct / 100;    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1678, effect_1678_def_spdef_boost_fixed)
SKILL_EFFECT(1857, effect_1857_pp_gate_power)
