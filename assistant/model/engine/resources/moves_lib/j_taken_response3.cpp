 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
EffectResult effect_1085_low_taken_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1085, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1085, args,
                     "1085 布局=[owner,target,回合,阈值,固伤]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int fixed = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1085, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0 && fixed > 0, 1085, args,
                     "需要 回合/阈值/固伤 > 0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
     
    limited_skill::during(ctx,self,1085,EventType::EVENT_TAKE_DAMAGE,rounds,
        [self, threshold, fixed](BattleContext* c, const BattleEvent& ev) {
            if(ev.target==self && ev.actor==1-self && ev.damage_kind==int(DamageKind::NORMAL)
               && ev.amount>0 && ev.amount<threshold)
                g_core->fixed_damage(c,ev.actor,fixed);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1617_taken_roll_self_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1617, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1617, args,
                     "1617 布局=[owner,target,回合,概率,异常码,提升]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int up = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1617,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && up > 0, 1617, args,
                     "需要 回合/概率/提升 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1617, args, "异常码越界（≤43）");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1617, rounds, {up},
        [](BattleContext* c, int owner, int foe, const int* p) {
            all_stats_up(c, owner, p[0]);
        });
    limited_skill::during(ctx, self, 1617, limited_skill::kAttackedEvents, rounds,
        [self, opp, chance, anomaly, up](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1617)) {
                return;
            }
            limited_skill::responded(c, self, 1617);
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self, chance,
                ChanceSource::Skill);
            if (anomaly_triggered(r)) {
                return;
            }
            all_stats_up(c, self, up);    
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1085, effect_1085_low_taken_fixed);
SKILL_EFFECT(1617, effect_1617_taken_roll_self_up);
