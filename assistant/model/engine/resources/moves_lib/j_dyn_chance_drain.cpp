 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
void j93_drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
 
EffectResult effect_1365_dyn_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1365, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1365, args,
                     "1365 布局=[owner,target,基础概率,异常码,步长,增量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base_chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int step = args.int_args[4];
    const int up = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1365, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base_chance > 0 && step > 0, 1365, args, "需要 基础概率/步长 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1365, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const int max_hp = max_hp_of(ctx, owner);
    const int lost_pct = (max_hp - ctx->getPet(owner).hp) * 100 / max_hp;
    const int chance =
        std::min(100, base_chance + (step > 0 ? lost_pct / step * up : 0));
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1189_second_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1189, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1189, args,
                     "1189 布局=[owner,target,点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1189, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 1189, args, "需要 点数 > 0");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    j93_drain_points(ctx, owner, opp, points);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1365, effect_1365_dyn_chance_anomaly)
SKILL_EFFECT(1189, effect_1189_second_drain)
