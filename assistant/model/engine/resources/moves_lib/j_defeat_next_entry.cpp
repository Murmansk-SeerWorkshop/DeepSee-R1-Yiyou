 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_c96f4dff_next.h"

#include <vector>

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

constexpr int k601PendingBase = 996010100;    
constexpr int k601ArmedBase = 996010200;      
constexpr int k601AuditBase = 996012200;      

bool anomaly_landed(ApplyAnomalyResult r) {
    switch (r) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
        case ApplyAnomalyResult::CONVERTED:
            return true;
        default:
            return false;
    }
}

 
 
EffectResult effect_601_defeat_next_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 601, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 601, args,
                     "601 布局=[owner,target,d0..d5]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 601,
                     args, "需要 owner/target ∈ {0,1}");
    std::vector<int> deltas;
    for (int i = 0; i < 6; ++i) {
        deltas.push_back(args.int_args[2 + i]);
    }

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, self, ctx->roundCount,  1,  false,
        [self, opp, deltas](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != opp || ev.actor != self) {
                return;    
            }
            for (int i = 0; i < 6; ++i) {
                c->plugin_storage[k601PendingBase + opp * 10 + i] = deltas[i];
            }
            c->plugin_storage[k601ArmedBase + opp] = 1;
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self], 2162);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,  0,  false,
        [self, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;
            }
            if (c->plugin_storage.find(k601ArmedBase + opp) == c->plugin_storage.end()) {
                return;    
            }
            std::vector<int> deltas(6, 0);
            for (int i = 0; i < 6; ++i) {
                const auto it = c->plugin_storage.find(k601PendingBase + opp * 10 + i);
                deltas[i] = it == c->plugin_storage.end() ? 0 : any_int_or(it->second);
                c->plugin_storage[k601PendingBase + opp * 10 + i] = 0;
            }
            c->plugin_storage[k601ArmedBase + opp] = 0;    
            int applied = 0;
            for (int i = 0; i < 6; ++i) {
                const int delta = deltas[i];
                if (delta == 0) {
                    continue;
                }
                const int slot = kStatMap[i];
                if (delta > 0) {
                    if (g_core && g_core->stat_change) {
                        (void)g_core->stat_change(c, opp, slot, delta);
                        ++applied;
                    }
                } else {
                    if (g_core && g_core->stat_drop) {
                        (void)g_core->stat_drop(c, opp, slot, -delta, self);
                        ++applied;
                    }
                }
            }
            c->plugin_storage[k601AuditBase + opp] = applied;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2162_defeat_next_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2162, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2162, args,
                     "2162 布局=[owner,target,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2162,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2162, args, "异常码越界");

    ade_c96f4dff_next::arm(ctx, self, anomaly);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(601, effect_601_defeat_next_stats)
SKILL_EFFECT(2162, effect_2162_defeat_next_anomaly)
