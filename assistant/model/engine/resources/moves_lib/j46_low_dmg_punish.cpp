 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int kAccKeyBase = 990129001;

int j46_accum(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second);
}

 
EffectResult j46_742_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->apply_anomaly_checked || !a.int_args
        || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int threshold = a.int_args[3];
    const int anomaly = a.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int key = kAccKeyBase + self;
    const int dealt = j46_accum(c, key);
    c->plugin_storage[key] = 0;    
    if (dealt >= threshold) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                        self, 100, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_742_low_dmg_punish_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 742, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 742, args,
                     "布局=[owner,target,rounds,threshold,anomaly]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 742, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 742, args, "需要 rounds>0 && threshold>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 742, args, "异常码越界");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int key = kAccKeyBase + self;
    ctx->plugin_storage[key] = 0;
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount, rounds,  false,
        [self, opp, key](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)
                || ev.actor != opp || ev.amount <= 0) {
                return;
            }
            const auto it = c->plugin_storage.find(key);
            const int cur = (it != c->plugin_storage.end())
                                ? any_int_or(it->second)
                                : 0;
            c->plugin_storage[key] = cur + ev.amount;
        },
        WatcherScope::TEAM);
     
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 742, rounds,
                          {self, opp, rounds, threshold, anomaly}, &j46_742_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(742, effect_742_low_dmg_punish_window)
