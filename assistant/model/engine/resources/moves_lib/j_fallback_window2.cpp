 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult j167_1353_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    (void)args.int_args[4];
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    limited_skill::responded(ctx, self, 1353);
     
    if (ctx->is_second_mover(self)) {
        (void)g_core->break_round_effects(ctx,opp);
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    (void)g_core->break_round_effects(ctx, opp);    
    return EffectResult::kOk;
}

 
EffectResult effect_1353_first_roll_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1353, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1353, args,
                     "1353 布局=[owner,target,rounds,chance,anomaly]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1353,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0, 1353, args,
                     "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1353, args,
                     "异常码越界（≤43）");
    limited_skill::otherwise(ctx, self, 1353, args.int_args[2], {},
        [](BattleContext* c, int s, int foe, const int* p) {
            g_core->break_round_effects(c, foe);
        });
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1353, args.int_args[2],
                              {self, opp, args.int_args[3], args.int_args[4], 0},
                              &j167_1353_tick);
    }
    return EffectResult::kOk;
}

 
void j167_1427_round(BattleContext* ctx, int self, int chance, int down) {
    if (roll_skill_percent(*ctx, 1427, 0, self, self, chance)) {
        ctx->ws.dodge_rate[self] = 1.0f;    
        return;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self, down](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;
            }
            d.reduce_general(down);    
        });
}

 
EffectResult j167_1427_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    j167_1427_round(ctx, args.int_args[0], args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;
}

 
EffectResult effect_1427_dodge_or_reduce_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1427, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1427, args,
                     "1427 布局=[owner,target,rounds,chance,down]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1427,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[4] > 0,
                     1427, args, "需要 回合/概率/减伤 > 0");
     
    j167_1427_round(ctx, self, args.int_args[3], args.int_args[4]);
    if (args.int_args[2] > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1427,
                                    args.int_args[2] - 1,
                                    {self, opp, args.int_args[3], args.int_args[4]},
                                    &j167_1427_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1353, effect_1353_first_roll_break);
SKILL_EFFECT(1427, effect_1427_dodge_or_reduce_window);
