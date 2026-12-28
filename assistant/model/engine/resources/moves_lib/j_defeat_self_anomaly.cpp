 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1933AuditBase = 990193300;    

 
 
EffectResult effect_1933_defeat_self_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1933, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1933, args,
                     "1933 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1933, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1933, args, "需要 概率∈[0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1933, args,
                     "1933 {1} 异常码超出 0-43");
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  1,
         true,
        [owner, opp, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.target != opp) {
                return;    
            }
            c->plugin_storage[k1933AuditBase + owner] = anomaly;
            if (!g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            (void)g_core->apply_anomaly_checked(c, owner, anomaly, random_anomaly_duration(),
                                                owner, chance, ChanceSource::Skill);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1933, effect_1933_defeat_self_anomaly)
