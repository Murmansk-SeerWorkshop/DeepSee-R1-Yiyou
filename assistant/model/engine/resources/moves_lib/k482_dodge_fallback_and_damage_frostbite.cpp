 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1442AuditBase = 1014420000;    
constexpr int k109AuditBase  = 1001090000;    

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

 
bool k482_anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 
 
EffectResult k482_1442_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[1];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = pct / 100.0f;
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 6)) + 1);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult k482_1442_fallback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct2 = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int start = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
         
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 15), 4);
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 15), 3);
        return EffectResult::kOk;    
    }
    if (storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 7)) == 1
        && storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 8)) == ctx->roundCount) {
         
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 15), 2);
        return EffectResult::kOk;
    }
    if (pct2 < 0 || pct2 > 100 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 15), 1);
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, pct2, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 10),
                          storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 10)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 11),
                          static_cast<int>(r));
    if (k482_anomaly_landed(r)) {
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 12),
                              storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 12)) + 1);
        set_storage_int_local(ctx, audit_key_of(k1442AuditBase, owner, 13), ctx->roundCount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1442_dodge_rounds_with_fallback(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1442, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1442, args,
                     "1442 布局=[owner,target,回合,闪避%,回退%,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    const int pct2 = args.int_args[4];
    const int anomaly = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1442,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0 && pct <= 100 && pct2 >= 0 && pct2 <= 100, 1442,
                     args, "需要 回合>0、%∈[0,100]×2（0%=关闸档在位消费）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1442, args,
                     "需要 异常码 ∈ [0,43]");
     
     
    ctx->ws.dodge_rate[self] = pct / 100.0f;
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1442)
        : EffectWindowKind::InRounds;
    const int start = ctx->round_effect_start_round(self, rounds, wk);
     
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 1), pct);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 2), pct2);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 3), anomaly);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 4), start);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 5), start + rounds - 1);
     
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 7), 0);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 8), -1);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 9), 0);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 10), 0);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 11), -1);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 12), 0);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 13), -1);
    set_storage_int_local(ctx, audit_key_of(k1442AuditBase, self, 15), 0);
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, self,  1442, rounds,
                          {self, pct}, &k482_1442_dodge_tick);
     
    register_round_effect(ctx, State::BATTLE_ROUND_END, self,  1442, rounds,
                          {self, opp, pct2, anomaly, start}, &k482_1442_fallback_tick);
     
     
     
    const int watcher_handle_key = audit_key_of(k1442AuditBase, self, 14);
    const int old_watcher = storage_int_local(ctx, watcher_handle_key, -1);
    if (old_watcher >= 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID,  self,  start,
         rounds,  false,
        [self, opp, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp || ev.target != self) {
                return;    
            }
            if (pct <= 0) {
                return;    
            }
             
            const int lo = storage_int_local(c, audit_key_of(k1442AuditBase, self, 4));
            const int hi = storage_int_local(c, audit_key_of(k1442AuditBase, self, 5));
            if (c->roundCount < lo || c->roundCount > hi) {
                return;
            }
             
             
            const int idx = c->roundChoice[opp][1];
            const auto& skills = c->getPet(opp).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;
            }
             
            set_storage_int_local(c, audit_key_of(k1442AuditBase, self, 7), 1);
            set_storage_int_local(c, audit_key_of(k1442AuditBase, self, 8), c->roundCount);
            set_storage_int_local(c, audit_key_of(k1442AuditBase, self, 9),
                                  storage_int_local(c, audit_key_of(k1442AuditBase, self, 9)) + 1);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, watcher_handle_key, handle);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_109_damage_window_frostbite(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 109, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 109, args,
                     "109 布局=[owner,target,回合,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 109,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0 && pct <= 100, 109, args,
                     "需要 回合>0、%∈[0,100]（0%=关闸档在位消费）");
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 109)
        : EffectWindowKind::InRounds;
    const int start = ctx->round_effect_start_round(self, rounds, wk);
    const int hi = start + rounds - 1;
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 1), pct);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 2), start);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 3), hi);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 4), 0);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 5), -1);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 6), -1);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 7), -1);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 8), 0);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 10), -1);
    set_storage_int_local(ctx, audit_key_of(k109AuditBase, self, 15), 0);
     
     
     
     
    const int watcher_handle_key = audit_key_of(k109AuditBase, self, 9);
    const int old_watcher = storage_int_local(ctx, watcher_handle_key, -1);
    if (old_watcher >= 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE,  self,  start,
         rounds,  false,
        [self, opp, pct, start, hi](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self || ev.target != opp) {
                return;    
            }
            if (ev.amount <= 0) {
                return;    
            }
             
            if (c->roundCount < start || c->roundCount > hi) {
                return;
            }
            if (pct <= 0) {
                return;    
            }
            set_storage_int_local(c, audit_key_of(k109AuditBase, self, 4),
                                  storage_int_local(c, audit_key_of(k109AuditBase, self, 4)) + 1);
            set_storage_int_local(c, audit_key_of(k109AuditBase, self, 5), c->roundCount);
            set_storage_int_local(c, audit_key_of(k109AuditBase, self, 10), ev.amount);
            if (!g_core || !g_core->apply_anomaly_checked) {
                set_storage_int_local(c, audit_key_of(k109AuditBase, self, 15), 1);
                return;
            }
             
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, static_cast<int>(AbnormalStatusId::Frostbite),
                random_anomaly_duration(), self, pct, ChanceSource::Skill);
            set_storage_int_local(c, audit_key_of(k109AuditBase, self, 6),
                                  k482_anomaly_landed(r) ? 1 : 0);
            set_storage_int_local(c, audit_key_of(k109AuditBase, self, 7),
                                  static_cast<int>(r));
            if (k482_anomaly_landed(r)) {
                set_storage_int_local(c, audit_key_of(k109AuditBase, self, 8),
                                      storage_int_local(c, audit_key_of(k109AuditBase, self, 8)) + 1);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, watcher_handle_key, handle);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1442, effect_1442_dodge_rounds_with_fallback)
SKILL_EFFECT(109, effect_109_damage_window_frostbite)
