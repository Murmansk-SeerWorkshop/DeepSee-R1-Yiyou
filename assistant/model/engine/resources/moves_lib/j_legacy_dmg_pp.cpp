#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

 
EffectResult effect_105_missing_fraction_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 105, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 105, args,
                     "布局=[owner,target,denom]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 105, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(denom > 0, 105, args, "需要 denom>0");
    if (!g_core || !g_core->fixed_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int missing = max_hp_of(ctx, opp) - ctx->getPet(opp).hp;
    if (missing <= 0) {
        return EffectResult::kOk;    
    }
    const int dmg = missing / denom;
    if (dmg <= 0) {
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(opp).hp;
    (void)g_core->fixed_damage(ctx, opp, dmg);
    const int dealt = before - ctx->getPet(opp).hp;
    if (dealt > 0) {
        g_core->heal_amount(ctx, self, dealt);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_423_def_equal_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 423, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 423, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 423, args,
                     "owner/target 越界");
     
    const int defense =
        ctx->ws.getTempAbilityValue(opp, NumericalPropertyIndex::DEFENSE,
                                     false);
    if (defense <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->fixed_damage(ctx, opp, defense);
    return EffectResult::kOk;
}

 
EffectResult effect_656_chance_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 656, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 656, args,
                     "布局=[owner,target,pct,slots]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int slots = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 656, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(pct > 0 && slots > 0, 656, args, "需要 pct>0 && slots>0");
    if (!g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 656, 0, self, opp, pct)) {
        return EffectResult::kOk;
    }
     
    std::vector<int> all{0, 1, 2, 3, 4};
    const int n = std::min(slots, static_cast<int>(all.size()));
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, 656, 1, self, opp, i, static_cast<int>(all.size()) - 1);
        std::swap(all[static_cast<std::size_t>(i)], all[static_cast<std::size_t>(j)]);
        (void)g_core->pp_zero_slot(ctx, opp, all[static_cast<std::size_t>(i)], self);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(105, effect_105_missing_fraction_drain)
SKILL_EFFECT(423, effect_423_def_equal_fixed)
SKILL_EFFECT(656, effect_656_chance_random_pp_zero)
