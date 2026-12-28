 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "ade_3d4684ff_shields.h"

namespace {

 
inline int j39_count_boost_kinds(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
EffectResult j39_960_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    if (j39_count_boost_kinds(ctx, owner) <= 0) {
        return EffectResult::kOk;
    }
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                            owner, chance, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_960_boost_gate_skill_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 960, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 960, args,
                     "960 布局=[owner,target,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     960, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0, 960, args, "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 960, args, "需要 异常码 ∈ [0,43]");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 960, rounds, {owner, target, chance, anomaly},
                              &j39_960_round_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1013_boost_kinds_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1013, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1013, args,
                     "1013 布局=[owner,target,种数,点数]");
    const int owner = args.int_args[0];
    const int kinds_per = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1013, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds_per > 0 && points > 0, 1013, args, "需要 种数/点数 > 0");
    const int kinds = j39_count_boost_kinds(ctx, owner);
    const int groups = kinds / kinds_per;    
    if (groups <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).shield_bank_.add( 0, groups * points,  1013,
                                         0);
    self_shield::expire_on_leave(ctx, owner, 1013, 1013);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1451_hp_compare_shield_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1451, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1451, args,
                     "1451 布局=[owner,target,盾点,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int shield = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1451, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(shield > 0 && denom > 0, 1451, args, "需要 盾点/分母 > 0");
    const int my_hp = ctx->getPet(owner).hp;
    const int opp_hp = ctx->getPet(opp).hp;
    if (my_hp > opp_hp) {
        ctx->getPet(owner).shield_bank_.add( 0, shield,  1451,
                                             0);
        return EffectResult::kOk;
    }
    if (my_hp < opp_hp) {
        (void)heal_max_hp_fraction(ctx, owner, denom);    
    }
     
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(960, effect_960_boost_gate_skill_anomaly)
SKILL_EFFECT(1013, effect_1013_boost_kinds_shield)
SKILL_EFFECT(1451, effect_1451_hp_compare_shield_heal)
