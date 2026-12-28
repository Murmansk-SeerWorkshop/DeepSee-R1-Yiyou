 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
EffectResult j156_551_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int marked = a.int_args[0];
    if (marked < 0 || marked > 1) {
        return EffectResult::kOk;
    }
    amp_extra(c, 1 - marked, 100);    
    return EffectResult::kOk;
}

 
EffectResult effect_551_vulnerable_next(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 551, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 551, args,
                     "551 布局=[owner,target]（on_selected 绑定）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 551, args, "需要 owner ∈ {0,1}");
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, 1 - owner, 551,
                                 1, {1 - owner}, &j156_551_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1885_drain_pinkimmune_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1885, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1885, args,
                     "1885 布局=[owner,target,分母,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1885, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && chance > 0, 1885, args, "需要 分母/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1885, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->drain_hp || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const auto taken = absorb_hp::take(ctx, owner, opp, max_hp_of(ctx,opp)/denom, DamageKind::PERCENT_VALUE);
    if (taken.immune
        && is_valid_abnormal_status_id(anomaly)) {
        (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                            owner, chance, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_970_double_reversal_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 970, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 970, args,
                     "970 布局=[owner,target,先制]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int prio = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     970, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(prio > 0, 970, args, "需要 先制 > 0");
    if (!g_core || !g_core->stat_boost_reversal) {
        return EffectResult::kOk;
    }
    int boosted[BattleContext::kAbilityLevelSlotCount]{};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        boosted[i] = std::max(0, ctx->ability_levels[opp][i]);
    }
    if (g_core->stat_boost_reversal(ctx, opp) != StatReversalResult::REVERSED) {
         
        if (g_core->clear_stat_boosts) {
            (void)g_core->clear_stat_boosts(ctx, opp);
        }
        return EffectResult::kOk;
    }
    if (g_core->stat_drop) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            if (boosted[i] > 0) {
                 
                g_core->stat_drop(ctx, opp, i, boosted[i], owner);
            }
        }
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 970,
                                 1, {owner, 1 - owner, prio},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(551, effect_551_vulnerable_next)
SKILL_EFFECT(1885, effect_1885_drain_pinkimmune_anomaly)
SKILL_EFFECT(970, effect_970_double_reversal_prio)
