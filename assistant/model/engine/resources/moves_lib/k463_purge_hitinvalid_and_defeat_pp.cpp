 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k2226AuditBase = 1022260000;   
constexpr int k2027AuditBase = 1020270000;   

 
 
constexpr int k2027PendingKey = 990202701;   
constexpr int k2027SlotKey    = 990202702;   
constexpr int k2027WatchKey   = 990202703;   

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int stor_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_stor_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 

 
 
 
EffectResult effect_2226_purge_both_grant_hit_invalid(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2226, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2226, args,
                     "2226 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2226, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count > 0, 2226, args, "需要 次数 > 0");
    if (!g_core || !g_core->dispel_active_anomalies || !g_core->seal_skill) {
        set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 9), 1);   
        return EffectResult::kOk;
    }

     
    const int cured_self = g_core->dispel_active_anomalies(ctx, self);
    const int cured_opp = g_core->dispel_active_anomalies(ctx, opp);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 0), cured_self);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 1), cured_opp);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 3), count);

     
    if (cured_self + cured_opp <= 0) {
        set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 2), 0);
        return EffectResult::kOk;
    }
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 2), 1);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 6), ctx->roundCount);

     
    g_core->seal_skill(ctx, self, opp, 2226, false, true, count, 0,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 5),
                       stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 5)) + 1);
    set_stor_int_local(ctx, audit_key_of(k2226AuditBase, self, 4),
                       count);
    return EffectResult::kOk;
}

 

 
 
 
void k463_2027_enter_consume(BattleContext* c, const BattleEvent& ev, int self, int opp) {
    ElfPet& armed = c->getPet(self);
    const auto pend_it = armed.on_stage_storage.find(k2027PendingKey);
    if (pend_it == armed.on_stage_storage.end() || any_int_or(pend_it->second) <= 0) {
        return;    
    }
    const int amount = any_int_or(pend_it->second);
     
     
    const auto slot_it = armed.on_stage_storage.find(k2027SlotKey);
    const int armed_slot = slot_it == armed.on_stage_storage.end() ? -1
                                                                  : any_int_or(slot_it->second);
    if (armed_slot < 0 || armed_slot > 5 || c->on_stage[self] != armed_slot || armed.hp <= 0) {
        set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 9), 2);   
        return;
    }
     
    int rc = 0;
    if (g_core && g_core->pp_reduce) {
        rc = static_cast<int>(g_core->pp_reduce(c, opp, amount));
    } else {
        set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 9), 1);   
        return;
    }
     
    armed.on_stage_storage[k2027PendingKey] = 0;
    set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 2),
                       stor_int_local(c, audit_key_of(k2027AuditBase, self, 2)) + 1);
    set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 5), c->roundCount);
    set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 6), rc);
    set_stor_int_local(c, audit_key_of(k2027AuditBase, self, 7), amount);
}

EffectResult confirm_2027(BattleContext*, const EffectArgs&);
 
 
 
EffectResult k463_2027_defeat_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || amount <= 0) {
        return EffectResult::kOk;
    }
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 3), amount);
     
    if (ctx->getPet(opp).hp > 0) {
        set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 8), 0);   
        return EffectResult::kOk;
    }
     
     
    ElfPet& armed = ctx->getPet(self);
    if (armed.hp <= 0) {
        set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 8), 3);   
        return EffectResult::kOk;
    }
     
    const auto st = State::BATTLE_OPPONENT_DEFEAT_STATUS;
    Effect confirm(2027, 0, self, 0, EffectArgs(std::vector<int>{self, opp, amount}), &confirm_2027);
    auto ce = std::make_unique<ContinuousEffect>(confirm, st, self, 1, ctx->roundCount);
    ce->source_id_ = 2027;
    ctx->register_skill_effect(st, self, std::move(ce));
    return EffectResult::kOk;
}

EffectResult confirm_2027(BattleContext* ctx, const EffectArgs& args) {
    const int self = args.int_args[0], opp = args.int_args[1], amount = args.int_args[2];
    const int slot = ctx->on_stage[opp];
    ElfPet& armed = ctx->getPet(self);
    if (armed.hp <= 0 || ctx->getPet(opp).hp > 0 || !ctx->pet_death_notified[opp][slot]
        || ctx->last_damage_actor[opp][slot] != self) return EffectResult::kOk;
     
    armed.on_stage_storage[k2027PendingKey] = amount;
    armed.on_stage_storage[k2027SlotKey] = ctx->on_stage[self];
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 0), amount);
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 1),
                       stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 1)) + 1);
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 4), ctx->roundCount);
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 8), 1);   
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2027_defeat_next_enter_pp_reduce(BattleContext* ctx,
                                                     const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2027, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2027, args,
                     "2027 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2027, args, "需要 owner/target ∈ {0,1}");
    set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 3), amount);
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->pp_reduce) {
        set_stor_int_local(ctx, audit_key_of(k2027AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }

     
    ElfPet& pet = ctx->getPet(self);
    const int old_watcher = any_int_or(pet.on_stage_storage[k2027WatchKey]);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,
         0,  false,
        [self, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;    
            }
            k463_2027_enter_consume(c, ev, self, opp);
        },
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[self]);    
                                                      
    pet.on_stage_storage[k2027WatchKey] = watcher_id;

     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2027, 0, self,  0,
                 EffectArgs(std::vector<int>{self, opp, amount}), &k463_2027_defeat_bridge);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2027;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2226, effect_2226_purge_both_grant_hit_invalid)
SKILL_EFFECT(2027, effect_2027_defeat_next_enter_pp_reduce)
