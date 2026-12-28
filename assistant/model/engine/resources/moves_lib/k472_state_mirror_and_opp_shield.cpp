 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>
#include <utility>
#include <vector>

namespace {

 
constexpr int k91AuditBase = 1000910100;      
constexpr int k1938AuditBase = 1019380100;    

 
 
constexpr int k91EchoLedgerKey = k91AuditBase + 32;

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

 

 
 
using EchoLedger = std::vector<std::array<int, 4>>;

EchoLedger load_echo_ledger(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return {};
    }
    if (const auto* v = std::any_cast<EchoLedger>(&it->second)) {
        return *v;
    }
    return {};
}

void save_echo_ledger(BattleContext* ctx, int key, EchoLedger ledger) {
    ctx->plugin_storage[key] = std::move(ledger);
}

 
 
bool k472_mirror_apply(BattleContext* ctx, int self, int opp, int stat, int delta,
                       int win_lo, int win_hi) {
    const int ledger_key = k91EchoLedgerKey;
    EchoLedger ledger = load_echo_ledger(ctx, ledger_key);
     
    EchoLedger fresh;
    for (const auto& e : ledger) {
        if (e[0] == ctx->roundCount) {
            fresh.push_back(e);
        }
    }
    ledger = std::move(fresh);
     
     
     
    for (std::size_t i = 0; i < ledger.size(); ++i) {
        const auto& e = ledger[i];
        if (e[0] == ctx->roundCount && e[1] == opp && e[2] == stat && e[3] == delta) {
            ledger.erase(ledger.begin() + static_cast<long>(i));
            save_echo_ledger(ctx, ledger_key, std::move(ledger));
            set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 10),
                                  storage_int_local(ctx, audit_key_of(k91AuditBase, self, 10)) + 1);
            set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 13), delta);
            return false;
        }
    }
    if (!g_core || !g_core->stat_change) {
        set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 9), 1);
        save_echo_ledger(ctx, ledger_key, std::move(ledger));
        return false;
    }
     
     
    ledger.push_back({ctx->roundCount, self, stat, delta});
    save_echo_ledger(ctx, ledger_key, std::move(ledger));
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 0),
                          storage_int_local(ctx, audit_key_of(k91AuditBase, self, 0)) + 1);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 1), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 5), stat);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 6), delta);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 4), win_hi);
    const StatChangeResult r = g_core->stat_change(ctx, self, stat, delta);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 8), static_cast<int>(r));
    return true;
}

 
EffectResult effect_91_state_change_mirror_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 91, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 91, args,
                     "91 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 91,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 91, args, "需要 回合>0");
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 2), rounds);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 7),
                          storage_int_local(ctx, audit_key_of(k91AuditBase, self, 7)) + 1);
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 91)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 3), start_round);
    set_storage_int_local(ctx, audit_key_of(k91AuditBase, self, 4), start_round + rounds - 1);
    const int handle_key = audit_key_of(k91AuditBase, self, 12);
    if (const int old = storage_int_local(ctx, handle_key, 0); old > 0) {
        ctx->event_center_.remove_watcher(old);    
        set_storage_int_local(ctx, handle_key, 0);
    }
     
     
     
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_CHANGED,  self,  start_round,
         rounds,  false,
        [self, opp, win_lo = start_round, win_hi = start_round + rounds - 1](
            BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != opp) {
                return;    
            }
            if (ev.stat_index < 0 || ev.stat_index > 5 || ev.level_delta == 0) {
                return;    
            }
             
             
             
            if (c->roundCount < win_lo || c->roundCount > win_hi) {
                return;
            }
            (void)k472_mirror_apply(c, self, opp, ev.stat_index, ev.level_delta,
                                    win_lo, win_hi);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, handle_key, handle);
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_1938_shield_to_opponent(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1938, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1938, args,
                     "1938 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1938,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points >= 0, 1938, args, "需要 点数>=0（0=自然 no-op）");
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 1), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 2), points);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 3), opp);
    if (points <= 0) {
        return EffectResult::kOk;    
    }
    const int before = ctx->getPet(opp).shield_bank_.quantity_of( 1938);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 7), before);
     
    ctx->getPet(opp).shield_bank_.add( 0, points,  1938,
                                       0);
    const int after = ctx->getPet(opp).shield_bank_.quantity_of( 1938);
    if (after == before) {
        set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 9), 1);    
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 0),
                          storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 0)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 5)) + after - before);
    set_storage_int_local(ctx, audit_key_of(k1938AuditBase, self, 4), after);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(91, effect_91_state_change_mirror_window)
SKILL_EFFECT(1938, effect_1938_shield_to_opponent)
