 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"
#include "limited_skill.h"

namespace {

 
bool j9_try_anomaly(BattleContext* ctx, int owner, int target, int chance, int anomaly) {
    if (!g_core || !g_core->apply_anomaly_checked || chance <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return false;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    return anomaly_triggered(r);
}

 
void j9_all_stats_down(BattleContext* ctx, int owner, int target, int n) {
    if (!g_core || !g_core->stat_drop || n <= 0) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, n, owner);
    }
}

 
EffectResult effect_1322_onhit_anomaly_else_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1322, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1322, args,
                     "1322 布局=[owner,target,回合,概率,异常码,全属性降幅]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int drop = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1322, args, "需要 rounds>0");
    limited_skill::otherwise(ctx, self, 1322, rounds, {drop},
        [](BattleContext* c, int owner, int foe, const int* p) {
             
             
            if (executed_skill_this_round(c, foe) && executed_skill_is_attack(c, foe))
                j9_all_stats_down(c, owner, foe, p[0]);
        });
    limited_skill::during(ctx, self, 1322, limited_skill::kAttackedEvents, rounds,
        [self, chance, anomaly, drop](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1322)) {
                return;
            }
            limited_skill::responded(c, self, 1322);
            if (!j9_try_anomaly(c, self, ev.actor, chance, anomaly)) {
                j9_all_stats_down(c, self, ev.actor, drop);    
            }
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1200_onhit_anomaly_else_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1200, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1200, args,
                     "1200 布局=[owner,target,回合,概率,异常码]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1200, args, "需要 rounds>0");
     
    limited_skill::otherwise(ctx, self, 1200, rounds, {},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->break_round_effects(c, foe);
        });
    limited_skill::during(ctx, self, 1200, limited_skill::kAttackedEvents, rounds,
        [self, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1200)) return;
            limited_skill::responded(c, self, 1200);
            if (!j9_try_anomaly(c, self, ev.actor, chance, anomaly) && g_core && g_core->break_round_effects)
                g_core->break_round_effects(c, ev.actor);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1594_onhit_boost_else_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1594, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 1594, args,
                     "1594 布局=[owner,target,回合,概率,提升,概率2,降幅]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int up = args.int_args[4];
    const int chance2 = args.int_args[5];
    const int drop = args.int_args[6];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1594, args, "需要 rounds>0");
    constexpr int kSelfBoost = 0;
    constexpr int kAttackerDrop = 1;
    limited_skill::otherwise(ctx, self, 1594, rounds, {chance2, drop},
        [](BattleContext* c, int owner, int foe, const int* p) {
            if (roll_skill_percent(*c, 1594, kAttackerDrop, owner, foe, p[0]))
                j9_all_stats_down(c, owner, foe, p[1]);
        });
    limited_skill::during(ctx, self, 1594, limited_skill::kAttackedEvents, rounds,
        [self, chance, up, chance2, drop](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1594)) {
                return;
            }
            limited_skill::responded(c, self, 1594);
            bool raised = false;
            if (roll_skill_percent(*c, 1594, kSelfBoost, self, self, chance)) {
                for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i)
                    raised |= g_core->stat_change(c, self, i, up) == StatChangeResult::SUCCESS;
            }
            if (!raised && roll_skill_percent(*c, 1594, kAttackerDrop, self, ev.actor, chance2)) {
                j9_all_stats_down(c, self, ev.actor, drop);    
            }
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1599_onhit_dual_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1599, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 1599, args,
                     "1599 布局=[owner,target,回合,概率,异常码,概率2,异常码2]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int chance2 = args.int_args[5];
    const int anomaly2 = args.int_args[6];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1599, args, "需要 rounds>0");
    limited_skill::otherwise(ctx, self, 1599, rounds, {chance2, anomaly2},
        [](BattleContext* c, int owner, int foe, const int* p) {
            j9_try_anomaly(c, owner, foe, p[0], p[1]);
        });
    limited_skill::during(ctx, self, 1599, limited_skill::kAttackedEvents, rounds,
        [self, chance, anomaly, chance2, anomaly2](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 1599)) {
                return;
            }
            limited_skill::responded(c, self, 1599);
            if (!j9_try_anomaly(c, self, ev.actor, chance, anomaly)) {
                (void)j9_try_anomaly(c, self, ev.actor, chance2, anomaly2);    
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1322, effect_1322_onhit_anomaly_else_drop)
SKILL_EFFECT(1200, effect_1200_onhit_anomaly_else_break)
SKILL_EFFECT(1594, effect_1594_onhit_boost_else_drop)
SKILL_EFFECT(1599, effect_1599_onhit_dual_anomaly)
