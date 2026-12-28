 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kTriggersAuditBase = 991612100;    
constexpr int kResultAuditBase = 991612200;      
constexpr int kFallbackAuditBase = 991612300;    

void j303_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
void j303_on_take_damage(BattleContext* c, const BattleEvent& ev, int self, int threshold,
                         int pct, int anomaly, int fallback, int start, int expire) {
    if (!c || c->roundCount < start || c->roundCount >= expire) {
        return;    
    }
    if (ev.target != self || ev.amount <= 0) {
        return;    
    }
    limited_skill::responded(c, self, 1612);
    const int trig = any_int_or(c->plugin_storage[kTriggersAuditBase + self]) + 1;
    j303_set_storage(c, kTriggersAuditBase + self, trig);

    bool triggered = false;
    int result_code = -2;    
    if (ev.amount < threshold && pct > 0 && is_valid_abnormal_status_id(anomaly) && g_core
        && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, 1 - self, anomaly, random_anomaly_duration(), self, pct, ChanceSource::Skill);
        result_code = static_cast<int>(r);
        triggered = (anomaly_triggered(r));
    }
    j303_set_storage(c, kResultAuditBase + self, result_code);
    if (triggered) {
        j303_set_storage(c, kFallbackAuditBase + self, 0);
        return;
    }
    if (fallback > 0 && g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(c, 1 - self, fallback);
        j303_set_storage(c, kFallbackAuditBase + self, fallback);
    } else {
        j303_set_storage(c, kFallbackAuditBase + self, 0);
    }
}

}   

 
 
EffectResult effect_1612_takehit_threshold_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1612, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 1612, args,
                     "1612 布局=[owner,target,回合,阈值,pct,异常,固伤]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int pct = args.int_args[4];
    const int anomaly = args.int_args[5];
    const int fallback = args.int_args[6];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1612,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 1612, args, "需要 回合/阈值 > 0");
     
    EFFECT_ARG_GUARD(pct >= 0 && fallback >= 0, 1612, args, "需要 pct/固伤 ≥ 0");
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    limited_skill::otherwise(ctx, self, 1612, rounds, {fallback},
        [](BattleContext* c, int owner, int foe, const int* p) {
            if (p[0] > 0) g_core->fixed_damage(c, foe, p[0]);
        }, EffectWindowKind::InRounds);
    const int epoch = ctx->round_effect_valid_id[self];
    limited_skill::watch(ctx, self, 1612, EventType::EVENT_TAKE_DAMAGE,
        WatcherScope::ON_STAGE, expire - ctx->roundCount,
        [=](BattleContext* c, const BattleEvent& ev) {
            if (epoch != c->round_effect_valid_id[self]) return true;
            j303_on_take_damage(c, ev, self, threshold, pct, anomaly, fallback, start, expire);
            return false;
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(1612, effect_1612_takehit_threshold_anomaly)
