 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <memory>
#include <utility>
#include <vector>

namespace {

 
constexpr int k2039AuditBase = 1020390000;    
constexpr int k2306AuditBase = 1023060000;    
constexpr int k2039WatchBase = 1020390101;    
constexpr int k2306WatchBase = 1023060101;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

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

 
 
 
 

 
 
EffectResult k492_2039_fallback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    const int expire = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount != expire) {
        return EffectResult::kOk;    
    }
     
     
    const int flag_key = audit_key_of(k2039AuditBase, self, 7);
    if (storage_int_local(ctx, flag_key) > 0) {
        set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 9), 4);
        return EffectResult::kOk;
    }
     
    g_core->seal_skill(ctx, self, 1 - self, 2039, false, true, counts, 0,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 9), 0);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2039_boostlost_punish_fallback(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2039, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2039, args,
                     "2039 布局=[owner,target,回合,%,异常码,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int counts = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2039,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 2039, args, "需要 {1}% ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2039, args, "需要 {2} 异常码 ≤43");
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 1), chance);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 2), anomaly);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 3), counts);
     
    if (rounds <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 9), 3);
        return EffectResult::kOk;
    }
     
     
    const int old_watcher = storage_int_local(ctx, k2039WatchBase + 2 * self);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 7), 0);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 8), 0);
     
     
     
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 4), start);
    set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 5), expire);
     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount,
         rounds + 1,  false,
        [self, opp, chance, anomaly, start, expire, counts](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->apply_anomaly_checked) {
                return;    
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                set_storage_int_local(c, audit_key_of(k2039AuditBase, self, 6),
                                      storage_int_local(c, audit_key_of(k2039AuditBase, self, 6)) + 1);
                return;    
            }
             
            set_storage_int_local(c, audit_key_of(k2039AuditBase, self, 8), ev.stat_loss_kind);
            set_storage_int_local(c, audit_key_of(k2039AuditBase, self, 7),
                                  storage_int_local(c, audit_key_of(k2039AuditBase, self, 7)) + 1);
            const auto result = g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                                               self,  chance,
                                                              ChanceSource::Skill);
             
            const bool landed = anomaly_triggered(result);
            if (!landed && counts > 0) {
                g_core->seal_skill(c, self, opp, 2039, false, true, counts, 0, true, -1,
                                   EffectScope::ON_STAGE, false, 100, false);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, k2039WatchBase + 2 * self, watcher_id);
     
     
    if (counts > 0) {
        register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, self,
                               2039, rounds,
                              {self, opp, counts, expire - 1}, &k492_2039_fallback_tick);
    } else {
        set_storage_int_local(ctx, audit_key_of(k2039AuditBase, self, 9), 2);
    }
    return EffectResult::kOk;
}

 
 
 

 
 
EffectResult effect_2306_invalid_react_floor(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2306, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2306, args,
                     "2306 布局=[owner,target,次数,异常码,下限]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int floor_amt = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2306,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2306, args, "需要 {1} 异常码 ≤43");
    set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 0), counts);
    set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 1), anomaly);
    set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 2), floor_amt);
    set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 8)) + 1);
     
    if (counts <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 9), 3);
        return EffectResult::kOk;
    }
     
    const int old_watcher = storage_int_local(ctx, k2306WatchBase + 2 * self);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    set_storage_int_local(ctx, audit_key_of(k2306AuditBase, self, 3), counts);
     
     
     
     
    const int remain_key = audit_key_of(k2306AuditBase, self, 3);
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, self, ctx->roundCount,
         0,  false,
        [self, opp, anomaly, floor_amt, remain_key](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self || !g_core || !g_core->apply_anomaly_checked
                || !g_core->deal_pink_damage) {
                return;    
            }
            const int remaining = storage_int_local(c, remain_key);
            if (remaining <= 0) {
                return;    
            }
            set_storage_int_local(c, remain_key, remaining - 1);    
            set_storage_int_local(c, audit_key_of(k2306AuditBase, self, 4),
                                  storage_int_local(c, audit_key_of(k2306AuditBase, self, 4)) + 1);
            set_storage_int_local(c, audit_key_of(k2306AuditBase, self, 5), c->roundCount);
             
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(),  self,
                 100, ChanceSource::Skill);
            if (anomaly_landed(r)) {
                set_storage_int_local(c, audit_key_of(k2306AuditBase, self, 6),
                                      storage_int_local(c, audit_key_of(k2306AuditBase, self, 6)) + 1);
            }
             
             
             
            const int idx = c->roundChoice[self][1];
            const auto& skills = c->getPet(self).skills;
            const bool is_attack =
                idx >= 0 && idx < static_cast<int>(skills.size())
                && skills[static_cast<std::size_t>(idx)].type != SkillType::Attribute;
            if (is_attack && floor_amt > 0) {
                (void)g_core->deal_pink_damage(c, opp, floor_amt, DamageKind::FIXED, self);
                set_storage_int_local(c, audit_key_of(k2306AuditBase, self, 7),
                                      storage_int_local(c, audit_key_of(k2306AuditBase, self, 7)) + 1);
            }
             
            if (remaining - 1 <= 0) {
                const int wid = storage_int_local(c, k2306WatchBase + 2 * self);
                if (wid > 0) {
                    c->event_center_.remove_watcher(wid);
                }
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, k2306WatchBase + 2 * self, watcher_id);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2039, effect_2039_boostlost_punish_fallback)
SKILL_EFFECT(2306, effect_2306_invalid_react_floor)
