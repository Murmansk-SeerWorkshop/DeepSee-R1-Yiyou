 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <effects/damage_pipeline.h>

namespace {

 
constexpr int k1638AuditBase = 1016380100;    
constexpr int k1645AuditBase = 1016450000;    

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

 

 
 
 
void k461_1638_wire_hit_probe(BattleContext* ctx, int self) {
    const int wired_key = audit_key_of(k1638AuditBase, self, 11);
    if (storage_int_local(ctx, wired_key) == ctx->pipeline_valid_id[self]) {
        return;    
    }
    const int hit_key = audit_key_of(k1638AuditBase, self, 7);
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self, hit_key](BattleContext* c, int) {
            if (!c) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
             
             
            set_storage_int_local(c, hit_key, c->roundCount + 1);
        });
    set_storage_int_local(ctx, wired_key, ctx->pipeline_valid_id[self]);
}

 
 
 
EffectResult k461_1638_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int drop = args.int_args[2];
    const int start_round = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->roundCount < start_round) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 4),
                          storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 4)) + 1);
     
    const int hit_stamp = storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 7));
    const bool gate_open = (hit_stamp != ctx->roundCount + 1);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 0), gate_open ? 1 : 0);
    if (!gate_open) {
        return EffectResult::kOk;    
    }
    if (drop <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->stat_drop) {
        set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
     
     
    int ok_mask = 0, immune_mask = 0, floor_mask = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const StatDropResult r = g_core->stat_drop(ctx, opp, i, drop,  self);
        switch (r) {
            case StatDropResult::SUCCESS: ok_mask |= (1 << i); break;
            case StatDropResult::IMMUNE: immune_mask |= (1 << i); break;
            case StatDropResult::AT_FLOOR: floor_mask |= (1 << i); break;
            case StatDropResult::INVALID_PARAM: break;
        }
    }
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 12), ok_mask);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 13), immune_mask);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 14), floor_mask);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 5)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 6))
                              + (ok_mask != 0 ? 6 : 0));
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 1), ctx->roundCount);
    return EffectResult::kOk;
}

 
EffectResult effect_1638_unhit_all_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1638, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1638, args,
                     "1638 布局=[owner,target,回合,级数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int drop = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1638,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && drop >= 0, 1638, args, "需要 回合>0、级数>=0");
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 2), rounds);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 3), drop);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 8)) + 1);
     
    k461_1638_wire_hit_probe(ctx, self);
     
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1638)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    set_storage_int_local(ctx, audit_key_of(k1638AuditBase, self, 10), start_round);
    register_round_effect(ctx, State::BATTLE_ROUND_END, self,  1638, rounds,
                          {self, opp, drop, start_round}, &k461_1638_round_end_tick);
    return EffectResult::kOk;
}

 

 
 
void k461_1645_wire_reduce(BattleContext* ctx, int self) {
    const int wired_key = audit_key_of(k1645AuditBase, self, 1);
    if (storage_int_local(ctx, wired_key) == ctx->pipeline_valid_id[self]) {
        return;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int cnt_key = audit_key_of(k1645AuditBase, self, 0);
            const int remain = storage_int_local(c, cnt_key);
            if (remain <= 0) {
                return;    
            }
            set_storage_int_local(c, cnt_key, remain - 1);
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 10),
                                  storage_int_local(c, audit_key_of(k1645AuditBase, self, 10)) + 1);
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 11), c->roundCount);
            const int pct = storage_int_local(c, audit_key_of(k1645AuditBase, self, 4));
            if (pct > 0) {
                d.reduce_general(pct);    
            }
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 13), c->roundCount);
        });
    set_storage_int_local(ctx, wired_key, ctx->pipeline_valid_id[self]);
}

 
EffectResult effect_1645_attr_use_damage_reduce_ticket(BattleContext* ctx,
                                                       const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1645, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1645, args,
                     "1645 布局=[owner,target,回合,次数,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int counts = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1645,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && counts >= 0 && pct >= 0 && pct <= 100, 1645, args,
                     "需要 回合>0、次数>=0、%∈[0,100]");
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 2), rounds);
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 3), counts);
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 4), pct);
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 8)) + 1);
    if (counts <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1645)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 5), start_round);
    set_storage_int_local(ctx, audit_key_of(k1645AuditBase, self, 6), start_round + rounds - 1);
     
    k461_1645_wire_reduce(ctx, self);
     
     
     
     
     
    const int watcher_handle_key = audit_key_of(k1645AuditBase, self, 14);
    const int old_watcher = storage_int_local(ctx, watcher_handle_key, -1);
    if (old_watcher >= 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED,  self,  start_round,
         rounds,  false,
        [self, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp || ev.target != self || !ev.used_attribute) {
                return;    
            }
             
            const int win_lo = storage_int_local(c, audit_key_of(k1645AuditBase, self, 5));
            const int win_hi = storage_int_local(c, audit_key_of(k1645AuditBase, self, 6));
            if (c->roundCount < win_lo || c->roundCount > win_hi) {
                return;
            }
             
            const int counts = storage_int_local(c, audit_key_of(k1645AuditBase, self, 3));
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 0), counts);
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 12), c->roundCount);
            set_storage_int_local(c, audit_key_of(k1645AuditBase, self, 7),
                                  storage_int_local(c, audit_key_of(k1645AuditBase, self, 7)) + 1);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, watcher_handle_key, handle);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1638, effect_1638_unhit_all_drop)
SKILL_EFFECT(1645, effect_1645_attr_use_damage_reduce_ticket)
