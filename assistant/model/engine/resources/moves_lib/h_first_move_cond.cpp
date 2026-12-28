 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
int semantic_slot_to_engine(int semantic) {
    switch (semantic) {
        case 0: return 0;    
        case 1: return 2;    
        case 2: return 1;    
        case 3: return 3;    
        case 4: return 4;    
        case 5: return 5;    
        default: return -1;
    }
}

 
 
 
EffectResult effect_173_first_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 173, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 173, args,
                     "173 布局=[owner,target,chance,anomaly]（int_count>=4）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     173, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && is_valid_abnormal_status_id(anomaly), 173, args,
                     "需要 chance>=0 且 {1}=合法异常码");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                  chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_147_second_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 147, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 147, args,
                     "147 布局=[owner,target,chance,anomaly]（int_count>=4）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     147, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && is_valid_abnormal_status_id(anomaly), 147, args,
                     "需要 chance>=0 且 {1}=合法异常码");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                  chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_471_first_anomaly_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 471, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 471, args,
                     "471 布局=[owner,target,rounds]（int_count>=3）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 471, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 471, args, "需要 回合数 > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         0,  false, EffectScope::ON_STAGE,
                         0,  471);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_170_first_immune_and_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 170, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 170, args,
                     "170 布局=[owner,target,denom]（int_count>=3）");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 170, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0, 170, args, "需要 分母 > 0");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::DAMAGE, coverage_all(),
                         0,  1,
                         0,  false, EffectScope::ON_STAGE,
                         0,  170);
    ctx->grant_immunity(owner, ImmunityType::PINK_DAMAGE, coverage_all(),
                         0,  1,
                         0,  false, EffectScope::ON_STAGE,
                         0,  170);
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_158_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int slot_semantic = args.int_args[1];
    const int percent = args.int_args[2];
    const int levels = args.int_args[3];
    if (owner < 0 || owner > 1 || levels == 0 || percent <= 0) {
        return EffectResult::kOk;
    }
    const int engine_slot = semantic_slot_to_engine(slot_semantic);
    if (engine_slot < 0) {
        return EffectResult::kOk;
    }
     
    const int foe = 1 - owner;
    const int foe_slot = ctx->on_stage[foe];
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp > 0) {
        return EffectResult::kOk;    
    }
    if (ctx->last_damage_actor[foe][foe_slot] != owner) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*ctx, 158, 0, owner, owner, percent)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(ctx, owner, engine_slot, levels);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_158_kill_stat_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 158, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 158, args,
                     "158 布局=[owner,target,slot,percent,levels]（int_count>=5）");
    const int owner = args.int_args[0];
    const int slot_semantic = args.int_args[2];
    const int percent = args.int_args[3];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 158, args, "owner 越界");
    EFFECT_ARG_GUARD(slot_semantic >= 0 && slot_semantic <= 5, 158, args,
                     "{0}=语义序等级槽（攻,防,特攻,特防,速,命中）越界");
    EFFECT_ARG_GUARD(percent > 0 && levels != 0, 158, args, "需要 percent>0 且 levels!=0");
    Effect e(158, 0, owner, 1,
             EffectArgs(std::vector<int>{owner, slot_semantic, percent, levels}),
             &effect_158_kill_probe);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                 owner,  1, ctx->roundCount);
    ce->source_id_ = 158;
    ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, owner, std::move(ce));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(173, effect_173_first_chance_anomaly)
SKILL_EFFECT(147, effect_147_second_chance_anomaly)
SKILL_EFFECT(471, effect_471_first_anomaly_immune_window)
SKILL_EFFECT(170, effect_170_first_immune_and_heal)
SKILL_EFFECT(158, effect_158_kill_stat_up)
