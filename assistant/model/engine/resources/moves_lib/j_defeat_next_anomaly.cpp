 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1464AuditBase = 991464200;    
constexpr int k757AuditBase = 990757200;     
constexpr int k1464PendingBase = 991464100;  
constexpr int k757PendingBase = 990757100;   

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

 
void register_defeat_next_anomaly(BattleContext* ctx, int effect_id, int self, int opp, int state,
                                  int chance, int anomaly, int pending_base, int audit_base) {
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, self, ctx->roundCount,  1,  false,
        [effect_id, self, opp, state, chance, anomaly, pending_base](BattleContext* c,
                                                                  const BattleEvent& ev) {
            if (!c || ev.target != opp || ev.actor != self) {
                return;    
            }
            if (!g_core || !g_core->has_active_anomaly) {
                return;
            }
            if (!g_core->has_active_anomaly(c, opp, state)) {
                return;    
            }
            if (!roll_skill_percent(*c, effect_id, 0, self, opp, chance)) {
                return;    
            }
            c->plugin_storage[pending_base + opp] = anomaly;
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,  0,  false,
        [self, opp, pending_base, audit_base](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;
            }
            const auto it = c->plugin_storage.find(pending_base + opp);
            if (it == c->plugin_storage.end()) {
                return;    
            }
            const int anomaly = any_int_or(it->second, -1);
            c->plugin_storage[pending_base + opp] = 0;    
            if (anomaly < 0 || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self,  100,
                ChanceSource::Skill);
            c->plugin_storage[audit_base + opp] = anomaly_landed(r) ? 1 : 0;
        },
        WatcherScope::TEAM);
}

 
 
EffectResult effect_1464_defeat_next_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1464, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1464, args,
                     "1464 布局=[owner,target,状态,概率,异常]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int state = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1464,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(state), 1464, args, "状态码越界（≤43）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1464, args, "异常码越界（≤43）");
    register_defeat_next_anomaly(ctx, 1464, self, opp, state, chance, anomaly,
                                 k1464PendingBase, k1464AuditBase);
    return EffectResult::kOk;
}

 
 
EffectResult effect_757_defeat_next_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 757, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 757, args,
                     "757 布局=[owner,target,状态,概率,异常]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int state = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 757,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(state), 757, args, "状态码越界（≤43）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 757, args, "异常码越界（≤43）");
    register_defeat_next_anomaly(ctx, 757, self, opp, state, chance, anomaly,
                                 k757PendingBase, k757AuditBase);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1464, effect_1464_defeat_next_anomaly)
SKILL_EFFECT(757, effect_757_defeat_next_anomaly)
