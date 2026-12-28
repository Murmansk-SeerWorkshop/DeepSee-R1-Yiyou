 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_603_chance_anomaly_fixed_rounds(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 603, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 603, args, "需要 [owner,target,chance,anomaly,rounds]");
    EFFECT_ARG_GUARD(g_core && g_core->apply_anomaly_checked != nullptr, 603, args,
                     "需要 apply_anomaly_checked 原语");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 603, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 603, args, "异常码 {1} 越界");
    EFFECT_ARG_GUARD(rounds > 0, 603, args, "时长 {2} 非正");
     
     
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, rounds, owner, chance,
                                        ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_76_dot_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 76, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 76, args, "需要 [owner,target,per_round]");
    EFFECT_ARG_GUARD(g_core && g_core->deal_pink_damage != nullptr, 76, args,
                     "需要 deal_pink_damage 原语");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_round = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 76, args,
                     "owner/target 越界");
    ElfPet& foe = ctx->getPet(target);
    if (foe.hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->deal_pink_damage(ctx, target, per_round, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_76_chance_rounds_dot(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 76, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 76, args, "需要 [owner,target,chance,rounds,per_round]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int rounds = args.int_args[3];
    const int per_round = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 76, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(rounds > 0 && per_round > 0, 76, args, "rounds/per_round 非正");
    if (!roll_skill_percent(*ctx, 76, 0, owner, target, chance)) {
        return EffectResult::kOk;    
    }
     
    const std::vector<int> tick_args{owner, target, per_round};
    register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, owner, 76, rounds,
                          tick_args, &effect_76_dot_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_20_self_fatigue(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 20, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 20, args, "需要 [owner,target,chance,rounds]");
    EFFECT_ARG_GUARD(g_core && g_core->apply_anomaly_checked != nullptr, 20, args,
                     "需要 apply_anomaly_checked 原语");
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 20, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 20, args, "时长 {1} 非正");
     
     
    (void)g_core->apply_anomaly_checked(ctx, owner, static_cast<int>(AbnormalStatusId::Fatigue),
                                        rounds + 1, owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(603, effect_603_chance_anomaly_fixed_rounds)
SKILL_EFFECT(76, effect_76_chance_rounds_dot)
SKILL_EFFECT(20, effect_20_self_fatigue)
