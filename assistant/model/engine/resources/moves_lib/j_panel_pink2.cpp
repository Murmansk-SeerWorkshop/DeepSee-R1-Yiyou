 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j122_panel_pink_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int p1 = args.int_args[2];
    const int p2 = args.int_args[3];
    const int pct = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp || pct <= 0) {
        return EffectResult::kOk;
    }
    EFFECT_ARG_GUARD(p1 == 0, 670, args, "670 {1} 仅支持 0=自身（其余记档跳过）");
    NumericalPropertyIndex panel = NumericalPropertyIndex::PHYSICAL_ATTACK;
    if (p2 == 2) {
        panel = NumericalPropertyIndex::SPECIAL_ATTACK;    
    } else {
        EFFECT_ARG_GUARD(p2 == 0, 670, args, "670 {2} 仅支持 0=物攻/2=特攻（其余记档跳过）");
    }
    const int value = ctx->ws.getTempAbilityValue(owner, panel);
    const int pink = value * pct / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_534_panel_def_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 534, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 534, args,
                     "534 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     534, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int def_sum =
        ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::DEFENSE) +
        ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPECIAL_DEFENSE);
    const int pink = def_sum * 10 / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_670_panel_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 670, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 670, args,
                     "670 布局=[owner,target,回合,p1,p2,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     670, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 670, args, "需要 回合/pct > 0");
    (void)register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 670, rounds,
                                std::vector<int>{owner, opp, args.int_args[3],
                                                 args.int_args[4], pct},
                                &j122_panel_pink_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(534, effect_534_panel_def_pink)
SKILL_EFFECT(670, effect_670_panel_pink_window)
