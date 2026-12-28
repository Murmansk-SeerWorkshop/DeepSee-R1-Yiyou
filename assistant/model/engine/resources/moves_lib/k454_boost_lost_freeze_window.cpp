 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

namespace {

 
 
 
 
 
 
constexpr int k1389WatcherIdKey  = 1013890001;   
constexpr int k1389BreakCbIdKey  = 1013890002;   
 
 
 

int k1389_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
 
EffectResult k1389_window_tick(BattleContext* ctx, const EffectArgs& args) {
    (void)ctx;
    (void)args;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1389_boost_lost_freeze_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1389, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1389, args,
                     "1389 布局=[owner,target,回合,%,异常]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1389, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1389, args, "需要 回合 > 0");
     
     
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1389, args, "需要 % ∈ [0,100]");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }

     
     
     
     
    const int old_watcher = k1389_stor(ctx, k1389WatcherIdKey + 2 * self);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    const int old_break = k1389_stor(ctx, k1389BreakCbIdKey + 2 * self);
    if (old_break > 0) {
        ctx->event_center_.remove_watcher(old_break);
    }

    limited_skill::otherwise(ctx, self, 1389, rounds, {},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->break_round_effects(c, foe);
        });
     
    (void)register_round_effect(ctx, State::BATTLE_ROUND_START, self,  1389,
                                rounds, {self, opp, chance, anomaly}, &k1389_window_tick);

     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount,  rounds,
         false,
        [self, opp, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->apply_anomaly_checked
                || !g_core->break_round_effects) {
                return;    
            }
            limited_skill::responded(c, self, 1389);
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
            if (!anomaly_triggered(r)) {
                 
                 
                (void)g_core->break_round_effects(c, opp);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    ctx->plugin_storage[k1389WatcherIdKey + 2 * self] = watcher_id;

     
     
     
     
     
     
     
    auto self_id = std::make_shared<int>(0);
    const int break_cb = ctx->event_center_.register_watcher(
        EventType::EVENT_BREAK, self, ctx->roundCount,  rounds,
         false,
        [self_id, watcher_id, self](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            c->event_center_.remove_watcher(watcher_id);    
            c->event_center_.remove_watcher(*self_id);      
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    *self_id = break_cb;
    ctx->plugin_storage[k1389BreakCbIdKey + 2 * self] = break_cb;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1389, effect_1389_boost_lost_freeze_window)
