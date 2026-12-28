 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

namespace {

 
EffectResult j57_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[self] = true;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1357_second_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1357, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1357, args,
                     "1357 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1357, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1357, args, "需要 pct > 0");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    EffectArgs tick_args(std::vector<int>{owner, args.int_args[1], pct});
    return effect_set_damage_amp(ctx, tick_args);
}

 
 
EffectResult effect_1092_second_anomaly_or_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1092, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1092, args,
                     "1092 布局=[owner,target,异常码,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1092, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1092, args, "需要 分母 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1092, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    if (acting_side_is_first(ctx)) return EffectResult::kOk;
    if (anomaly_triggered(g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner,  100,
        ChanceSource::Skill))) {
        return EffectResult::kOk;
    }
    if (g_core->deal_pink_damage) {
         
        (void)g_core->deal_pink_damage(ctx, opp, ctx->getPet(owner).hp / denom,
                                       DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1401_second_anomaly_or_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1401, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1401, args,
                     "1401 布局=[owner,target,概率,异常码,必暴回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int crit_rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1401, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && crit_rounds > 0, 1401, args, "需要 概率/必暴回合 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1401, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (acting_side_is_first(ctx)) return EffectResult::kOk;
    if (anomaly_triggered(g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance,
        ChanceSource::Skill))) {
        return EffectResult::kOk;
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1401, crit_rounds,
                                {owner}, &j57_must_crit_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1357, effect_1357_second_amp)
SKILL_EFFECT(1092, effect_1092_second_anomaly_or_pink)
SKILL_EFFECT(1401, effect_1401_second_anomaly_or_crit)
