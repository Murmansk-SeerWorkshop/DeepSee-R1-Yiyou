#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {


 
EffectResult effect_61_random_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 61, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 61, args,
                     "61 布局=[owner,target]（on_selected 绑定）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 61, args, "需要 owner ∈ {0,1}");
    ctx->ws.skill_power_view[owner] = choose_skill_range(*ctx, 61, 1, owner, args.int_args[1], 50, 150);    
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_819_untouched_pink_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 819, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 819, args,
                     "819 布局=[owner,target,属性码,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int stat_idx = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     819, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(stat_idx >= 0 && stat_idx <= 4, 819, args,
                     "需要 属性码 ∈ [0,4]（5=体力）");
    EFFECT_ARG_GUARD(pct > 0, 819, args, "需要 pct > 0");
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->ws.round_taken_attack_damage[owner] > 0) return EffectResult::kOk;
    constexpr NumericalPropertyIndex stats[] = {
        NumericalPropertyIndex::PHYSICAL_ATTACK, NumericalPropertyIndex::DEFENSE,
        NumericalPropertyIndex::SPECIAL_ATTACK, NumericalPropertyIndex::SPECIAL_DEFENSE,
        NumericalPropertyIndex::SPEED};
    const int base = ctx->ws.getTempAbilityValue(owner, stats[stat_idx]);
    const int pink = base * pct / 100;
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
    const int dealt = before - ctx->getPet(opp).hp;
    if (dealt > 0) {
        (void)g_core->heal_amount(ctx, owner, dealt);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(61, effect_61_random_power)
SKILL_EFFECT(819, effect_819_untouched_pink_drain)
