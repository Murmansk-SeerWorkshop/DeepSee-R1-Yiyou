#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kAuditBase = 991975000;    

 
 
EffectResult j272_1975_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int clamped = std::min(pct, 100);
    ctx->ws.hit_rate_mod[opp] *= (1.0f - static_cast<float>(clamped) / 100.0f);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1975_dodge_hit_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1975, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1975, args,
                     "1975 布局=[owner,target,回合,闪避%,异常A,异常B]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int dodge = args.int_args[3];
    const int anomaly_a = args.int_args[4];
    const int anomaly_b = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1975, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1975, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(dodge >= 0 && dodge <= 100, 1975, args, "闪避率须在 [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly_a)
                         && is_valid_abnormal_status_id(anomaly_b),
                     1975, args, "异常码越界（≤43）");

     
    std::vector<int> tick_args{self, opp, dodge};
    (void)j272_1975_dodge_tick(ctx, EffectArgs(tick_args));
    const int start=register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1975, rounds,
                          std::move(tick_args), &j272_1975_dodge_tick);

     
    ctx->plugin_storage[kAuditBase + self] = -1;
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const int epoch=ctx->round_effect_valid_id[self];
    limited_skill::watch(ctx,self,1975,EventType::EVENT_HIT,WatcherScope::ON_STAGE,
        start+rounds-ctx->roundCount,
        [self, anomaly_a, anomaly_b,start,epoch](BattleContext* c, const BattleEvent& ev) {
            if (c->round_effect_valid_id[self]!=epoch) return true;
            if (c->roundCount<start) return false;
            if (!c || !g_core || !g_core->apply_anomaly_checked || ev.target != self) {
                return false;
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1 || attacker == self) {
                return false;
            }
             
            if (!executed_skill_is_attack(c, attacker)) {
                return false;
            }
            const int code = roll_skill_gate(*c, 1975, 0, self, attacker, 1, 2)
                ? anomaly_a : anomaly_b;
            c->plugin_storage[kAuditBase + self] = code;
            (void)g_core->apply_anomaly_checked(c, attacker, code, random_anomaly_duration(),
                                                self, 100, ChanceSource::Skill);
            return false;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1975, effect_1975_dodge_hit_anomaly)
