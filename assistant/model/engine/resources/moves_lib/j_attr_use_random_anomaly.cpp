 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1394AuditBase = 990139400;    

 
 
EffectResult effect_1394_attr_use_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1394, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1394, args,
                     "1394 布局=[owner,target,回合,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1394, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && count > 0, 1394, args, "需要 回合/种数 > 0");
    if (!g_core || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  rounds,
         false,
        [owner, opp, count](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || !ev.used_attribute
                || !g_core || !g_core->attach_random_anomalies) {
                return;    
            }
            const RandomAnomalyResult r = g_core->attach_random_anomalies(
                c, opp, anomaly_pool_all(), count,  100, owner,
                ChanceSource::Skill);
            c->plugin_storage[k1394AuditBase + owner] = r.landed;
        },
        WatcherScope::TEAM);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1394, effect_1394_attr_use_random_anomaly)
