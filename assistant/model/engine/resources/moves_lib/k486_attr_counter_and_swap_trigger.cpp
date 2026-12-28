 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <effects/damage_pipeline.h>

namespace {

 
constexpr int k2060AuditBase = 1020600000;    
constexpr int k1562AuditBase = 1015620000;    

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

 
bool k486_anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 

 
 
EffectResult effect_2060_attr_use_counter_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2060, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2060, args,
                     "2060 布局=[owner,target,回合,%,异常码,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int denom = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2060,
                     args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && chance <= 100 && denom > 0, 2060, args,
                     "需要 回合>0、概率∈[0,100]、分母>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2060, args, "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 15), 1);
        return EffectResult::kOk;
    }

     
     
     
    auto compensate = [](BattleContext* c, int self, int opp, const int* params) {
        const int denom = params[0];
        set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 1), 1);
        if (c->getPet(self).hp <= 0) {
            return;    
        }
        const int healed = heal_max_hp_fraction(c, self, denom);
        set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 8), healed);
        if (healed <= 0) {
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 10),
                                  storage_int_local(c,
                                      audit_key_of(k2060AuditBase, self, 10)) + 1);
            return;    
        }
        if (!g_core->deal_pink_damage) {
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 15), 2);
            return;
        }
        set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 14), healed);
        set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 10),
                              storage_int_local(c, audit_key_of(k2060AuditBase, self, 10))
                                  + 1);
        (void)g_core->deal_pink_damage(c,  opp, healed,
                                       DamageKind::PERCENT_VALUE, self);
    };
    limited_skill::otherwise(ctx, self, 2060, rounds, {denom}, compensate);
    const int start_round = register_round_effect(ctx, State::BATTLE_ROUND_START, self, 2060, rounds,
        {self}, [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    const int epoch = ctx->round_effect_valid_id[self];
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 3), rounds);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 4), chance);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 5), anomaly);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 6), denom);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 11), start_round);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 12), start_round + rounds - 1);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 0), -1);    
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 1), -1);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 7), -1);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 8), -1);
    set_storage_int_local(ctx, audit_key_of(k2060AuditBase, self, 14), -1);

     
     
     
    const int k2060HandleKey = 990206001;
    const int old_handle = storage_int_local(ctx, k2060HandleKey + self, -1);
    if (old_handle >= 0) {
        ctx->event_center_.remove_watcher(old_handle);
    }

     
     
     
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED,  self,  start_round,
         rounds,  false,
        [self, opp, chance, anomaly, denom, start_round, rounds, epoch, compensate](BattleContext* c,
                                                                 const BattleEvent& ev) {
            if (!c || ev.actor != opp || ev.target != self || !ev.used_attribute) {
                return;    
            }
             
            if (c->round_effect_valid_id[self] != epoch || c->roundCount < start_round ||
                c->roundCount > start_round + rounds - 1) {
                return;
            }
            limited_skill::responded(c, self, 2060);
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 13),
                                  storage_int_local(c, audit_key_of(k2060AuditBase, self, 13))
                                      + 1);
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 2), c->roundCount);
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 9),
                                  storage_int_local(c, audit_key_of(k2060AuditBase, self, 9))
                                      + 1);
             
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
            const bool landed = anomaly_triggered(r);
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 0), landed ? 1 : 0);
            set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 7),
                                  static_cast<int>(r));
            if (landed) {
                 
                set_storage_int_local(c, audit_key_of(k2060AuditBase, self, 1), 0);
                return;
            }
             
             
             
            compensate(c, self, opp, &denom);
        },
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[self]);    
    set_storage_int_local(ctx, k2060HandleKey + self, handle);
    return EffectResult::kOk;
}

 
 

 
 
 
 
 
EffectResult k486_1562_round_start_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance2 = args.int_args[2];
    const int anomaly2 = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || chance2 < 0
        || chance2 > 100 || !is_valid_abnormal_status_id(anomaly2)) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 14),
                          storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 14)) + 1);
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 15), 1);
        return EffectResult::kOk;
    }
     
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly2, random_anomaly_duration(), self, chance2, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 12),
                          k486_anomaly_landed(r) ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 13), static_cast<int>(r));
    return EffectResult::kOk;
}

 
 
EffectResult effect_1562_chance_anomaly_swap_window(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1562, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 1562, args,
                     "1562 布局=[owner,target,%,异常码,回合,%,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    const int chance2 = args.int_args[5];
    const int anomaly2 = args.int_args[6];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1562,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100 && rounds > 0 && chance2 >= 0
                         && chance2 <= 100, 1562, args,
                     "需要 概率∈[0,100]×2、回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly)
                         && is_valid_abnormal_status_id(anomaly2), 1562, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 15), 1);
        return EffectResult::kOk;
    }

     
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 2), chance);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 3), anomaly);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 4), rounds);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 5), chance2);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 6), anomaly2);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 0), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 1), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 7), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 8), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 9), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 10), 0);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 11), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 12), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 13), -1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 14), 0);

     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
    const bool landed = k486_anomaly_landed(r);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 0), landed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 7), static_cast<int>(r));
    if (!landed) {
        return EffectResult::kOk;    
    }

     
     
     
    const int start =
        ctx->round_effect_start_round(self, rounds, EffectWindowKind::NextRounds);
    const int until = start + rounds - 1;
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 1), 1);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 8), start);
    set_storage_int_local(ctx, audit_key_of(k1562AuditBase, self, 9), until);

     
    const int k1562HandleKey = 990156201;
    const int old_handle = storage_int_local(ctx, k1562HandleKey + self, -1);
    if (old_handle >= 0) {
        ctx->event_center_.remove_watcher(old_handle);
    }
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_SWAP,  self,  ctx->roundCount,
         rounds + 1,  false,
        [self, opp, chance2, anomaly2, start, until](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;    
                           
            }
            if (c->roundCount < start || c->roundCount > until) {
                return;    
            }
            set_storage_int_local(c, audit_key_of(k1562AuditBase, self, 10),
                                  storage_int_local(c, audit_key_of(k1562AuditBase, self, 10))
                                      + 1);
            set_storage_int_local(c, audit_key_of(k1562AuditBase, self, 11), c->roundCount);
             
             
             
             
             
            Effect e( 1562,  0,  self,  1,
                     EffectArgs(std::vector<int>{self, opp, chance2, anomaly2}),
                     &k486_1562_round_start_tick);
            auto ce = std::make_unique<ContinuousEffect>(std::move(e), State::BATTLE_ROUND_START,
                                                         self,  1,
                                                          c->roundCount);
            ce->source_id_ = 1562;
            c->register_skill_effect(State::BATTLE_ROUND_START, self, std::move(ce));
        },
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[self]);    
    set_storage_int_local(ctx, k1562HandleKey + self, handle);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2060, effect_2060_attr_use_counter_heal)
SKILL_EFFECT(1562, effect_1562_chance_anomaly_swap_window)
