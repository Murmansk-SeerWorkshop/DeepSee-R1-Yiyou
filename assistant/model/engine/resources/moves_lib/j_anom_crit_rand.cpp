#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j113_must_crit_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    c->ws.must_crit[a.int_args[0]] = true;
    return EffectResult::kOk;
}


 
 
EffectResult effect_1033_anomaly_or_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1033, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1033, args,
                     "1033 布局=[owner,target,概率,异常码,必暴回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int crit_rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1033, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && crit_rounds > 0, 1033, args, "需要 概率/必暴回合 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1033, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance,
        ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1033,
                                crit_rounds, {owner}, &j113_must_crit_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1144_rand_fixed_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1144, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1144, args,
                     "1144 布局=[owner,target,固低,固高]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1144, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(lo > 0 && hi >= lo, 1144, args, "需要 区间合法（低>0、高≥低）");
    if (!g_core || !g_core->fixed_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int amount = choose_skill_range(*ctx, 1144, 0, owner, opp, lo, hi, ChanceSingleton::SkipDraw);
    (void)g_core->fixed_damage(ctx, opp, amount);
    (void)g_core->heal_amount(ctx, owner, amount);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1033, effect_1033_anomaly_or_crit)
SKILL_EFFECT(1144, effect_1144_rand_fixed_drain)
