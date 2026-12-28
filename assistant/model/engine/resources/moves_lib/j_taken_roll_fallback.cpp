 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

}   

 
 
EffectResult effect_1195_taken_roll_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1195, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1195, args,
                     "1195 布局=[owner,target,rounds,chance,anomaly,fixed]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int fixed = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1195, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && fixed > 0, 1195, args,
                     "需要 回合/概率/固伤 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1195, args, "异常码越界（≤43）");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1195, rounds, {fixed},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->fixed_damage(c, foe, p[0]);
        });
    limited_skill::during(ctx, self, 1195, limited_skill::kAttackedEvents, rounds,
        [self, opp, chance, anomaly, fixed](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1195)) {
                return;
            }
            limited_skill::responded(c, self, 1195);
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self, chance,
                ChanceSource::Skill);
            if (anomaly_triggered(r)) {
                return;
            }
            (void)g_core->fixed_damage(c, opp, fixed);
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(1195, effect_1195_taken_roll_fallback)
