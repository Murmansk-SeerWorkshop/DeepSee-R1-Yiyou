#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
EffectResult j114_tick_first_penetrate_750(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->grant_penetration(owner,  1,  false,
                            true,  0,  1,
                           RuleCategory::PENETRATE_ATTACK, EffectScope::ON_STAGE,
                            750);
    return EffectResult::kOk;
}

EffectResult j114_tick_first_penetrate_1508(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->grant_penetration(owner,  1,  true,
                            false,  0,  1,
                           RuleCategory::PENETRATE_ATTACK, EffectScope::ON_STAGE,
                            1508);
    return EffectResult::kOk;
}

 
void j114_register_first_move_tick(BattleContext* ctx, int owner, int effect_id,
                                   EffectFn tick) {
    (void)register_round_effect(ctx, State::BATTLE_FIRST_ACTION_START, owner, effect_id,
                                 1, std::vector<int>{owner}, tick);
}

 
 
EffectResult effect_750_first_ignore_damage_limit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 750, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 750, args,
                     "750 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 750, args, "需要 owner ∈ {0,1}");
    j114_register_first_move_tick(ctx, owner, 750, &j114_tick_first_penetrate_750);
    return EffectResult::kOk;
}

 
EffectResult effect_1508_first_ignore_attack_immunity(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1508, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1508, args,
                     "1508 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1508, args, "需要 owner ∈ {0,1}");
    j114_register_first_move_tick(ctx, owner, 1508, &j114_tick_first_penetrate_1508);
    return EffectResult::kOk;
}

 
 
EffectResult effect_790_window_ignore_damage_limit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 790, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 790, args,
                     "790 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0, 790, args, "需要 owner∈{0,1} 回合>0");
    ctx->grant_penetration(owner,  1,  false,
                            true,  0,  rounds,
                           RuleCategory::PENETRATE_ATTACK, EffectScope::ON_STAGE,
                            790);
     
     
    ctx->ws.attack_credential[owner].ignore_damage_limit = true;
    return EffectResult::kOk;
}

 
 
EffectResult effect_680_first_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 680, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 680, args,
                     "680 布局=[owner,target,概率,异常码,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     680, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && rounds > 0, 680, args, "需要 概率/回合 > 0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, rounds, owner, chance,
                                        ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1467_random_boost_first_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1467, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1467, args,
                     "1467 布局=[owner,target,项数,增量]");
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && count > 0 && delta > 0, 1467, args,
                     "需要 owner∈{0,1} 项数/增量>0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int step = acting_side_is_first(ctx) ? delta * 2 : delta;    
    std::vector<int> slots;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        slots.push_back(i);
    }
    for (int k = 0; k < count && !slots.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 1467, 0, owner, owner, 0, static_cast<int>(slots.size()) - 1);
        (void)g_core->stat_change(ctx, owner, slots[static_cast<std::size_t>(pick)], step);
        slots.erase(slots.begin() + pick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_528_first_stat_drop_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 528, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 528, args,
                     "528 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0, 528, args,
                     "需要 owner∈{0,1} 回合>0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),  0,
                        rounds,  0,  false,
                        EffectScope::ON_STAGE,  0,  528);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1254_first_break_rounds(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1254, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1254, args,
                     "1254 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1254, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    (void)g_core->break_round_effects(ctx, opp);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(750, effect_750_first_ignore_damage_limit)
SKILL_EFFECT(1508, effect_1508_first_ignore_attack_immunity)
SKILL_EFFECT(790, effect_790_window_ignore_damage_limit)
SKILL_EFFECT(680, effect_680_first_anomaly)
SKILL_EFFECT(1467, effect_1467_random_boost_first_double)
SKILL_EFFECT(528, effect_528_first_stat_drop_immune)
SKILL_EFFECT(1254, effect_1254_first_break_rounds)
