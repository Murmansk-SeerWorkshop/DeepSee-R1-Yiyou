 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k2035AuditBase = 1020350000;    
constexpr int k2035BridgeBase = 1020350100;   
                                              
constexpr int k728AuditBase = 1000728000;     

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

 
bool k481_self_has_boost(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
 
 
 

EffectResult k481_2035_stat_drop_tick(BattleContext* ctx, const EffectArgs& args);

 
 
 
void k481_2035_on_hit(BattleContext* c, const BattleEvent& ev) {
    if (!c || ev.type != EventType::EVENT_HIT) {
        return;
    }
    const int self = ev.actor;    
    if (self < 0 || self > 1) {
        return;
    }
     
     
    if (!executed_skill_is_attack(c, self)) {
        return;
    }
     
    int remaining = storage_int_local(c, audit_key_of(k2035AuditBase, self, 3), 0);
    if (remaining <= 0) {
        return;
    }
    const int per = storage_int_local(c, audit_key_of(k2035AuditBase, self, 1), 0);
    const int level = storage_int_local(c, audit_key_of(k2035AuditBase, self, 2), 0);
     
    int slot = -1;
    if (c->roundChoice[self][0] == 1  ) {
        const int idx = c->roundChoice[self][1];
        const int n = static_cast<int>(c->getPet(self).skills.size());
        if (idx >= 0 && idx < n) {
            slot = idx;
        }
    }
    if (slot < 0) {
        set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 15), 2);
        return;
    }
    if (!g_core || !g_core->pp_zero_slot) {
        set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 15), 1);
        return;
    }
     
     
    const int before = c->getPet(self).skills[static_cast<std::size_t>(slot)].pp;
    (void)g_core->pp_zero_slot(c, self, slot,  self);
    const int after = c->getPet(self).skills[static_cast<std::size_t>(slot)].pp;
    const int consumed = before - after;
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 5), consumed);
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 7), c->roundCount);
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 9), slot);
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 8),
                          storage_int_local(c, audit_key_of(k2035AuditBase, self, 8)) + consumed);
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 4),
                          storage_int_local(c, audit_key_of(k2035AuditBase, self, 4)) + 1);
     
    --remaining;
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 3), remaining);
    if (remaining <= 0) {
        const int wid = storage_int_local(c, audit_key_of(k2035AuditBase, self, 14), 0);
        if (wid > 0) {
            c->event_center_.remove_watcher(wid);
        }
        set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 14), 0);
    }
     
    int steps = 0;
    if (per > 0 && consumed > 0) {
        steps = consumed / per;
    }
    const int total = steps * level;
    set_storage_int_local(c, audit_key_of(k2035AuditBase, self, 6), total);
    if (total <= 0) {
        return;
    }
     
     
     
     
     
     
    set_storage_int_local(c, audit_key_of(k2035BridgeBase, self, 0),
                          storage_int_local(c, audit_key_of(k2035BridgeBase, self, 0)) + total);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(2035, 0, self, -1, EffectArgs(std::vector<int>{self}),
                     &k481_2035_stat_drop_tick);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     c->roundCount);
        ce->source_id_ = 2035;
        c->register_skill_effect(st, self, std::move(ce));
    }
}

 
 
 
 
 
EffectResult k481_2035_stat_drop_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - self;
    const int pending = storage_int_local(ctx, audit_key_of(k2035BridgeBase, self, 0), 0);
    int ok_mask = 0;
    int immune_mask = 0;
    int floor_mask = 0;
    if (pending > 0) {
        if (ctx->getPet(opp).hp > 0 && g_core && g_core->stat_drop) {
            for (int s = 0; s < 6; ++s) {
                const StatDropResult r = g_core->stat_drop(ctx, opp, s, pending, self);
                switch (r) {
                    case StatDropResult::SUCCESS:
                        ok_mask |= (1 << s);
                        break;
                    case StatDropResult::IMMUNE:
                        immune_mask |= (1 << s);
                        break;
                    case StatDropResult::AT_FLOOR:
                        floor_mask |= (1 << s);
                        break;
                    default:
                        break;
                }
            }
        }
        set_storage_int_local(ctx, audit_key_of(k2035BridgeBase, self, 0), 0);    
    }
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 10), ok_mask);
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 11), immune_mask);
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 12), floor_mask);
    return EffectResult::kOk;
}

 
EffectResult effect_2035_pp_drain_allstat_steps(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2035, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2035, args,
                     "2035 布局=[owner,target,次数,每档点数,每档级数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int per = args.int_args[3];
    const int level = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2035,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(per > 0, 2035, args, "需要 {1} 每档点数 > 0（除数）");
     
     
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 0), times);
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 1), per);
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 2), level);
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 13),
                          storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 13)) + 1);
    if (times <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int old_watcher = storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 14), 0);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 3), times);
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, ctx->roundCount,
         0,    
         false, &k481_2035_on_hit,
        WatcherScope::ON_STAGE,    
         ctx->watcher_valid_id[self]);    
    set_storage_int_local(ctx, audit_key_of(k2035AuditBase, self, 14), watcher_id);
    return EffectResult::kOk;
}

 
 
 
 
 
 

 
 
EffectResult k481_728_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k728AuditBase, self, 5)) + 1);
     
    if (ctx->getPet(self).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 9), 3);
        return EffectResult::kOk;
    }
    const int amount = max_hp_of(ctx, opp) / denom;    
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 3), amount);
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 2), ctx->roundCount);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    const int hp0 = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, self);
    const int actual = hp0 - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 4), actual);
    if (actual > 0) {
        set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 7),
                              storage_int_local(ctx, audit_key_of(k728AuditBase, self, 7)) + 1);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_728_boost_gate_round_end_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 728, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 728, args,
                     "728 布局=[owner,target,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 728,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 728, args, "需要 {0} 分母 > 0");
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 0), denom);
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k728AuditBase, self, 8)) + 1);
     
     
    const bool gate = k481_self_has_boost(ctx, self);
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 1), gate ? 1 : 0);
    if (!gate) {
        return EffectResult::kOk;
    }
     
     
    register_round_effect(ctx, State::BATTLE_ROUND_END, self,  728,
                           1, {self, opp, denom}, &k481_728_round_end_tick);
    set_storage_int_local(ctx, audit_key_of(k728AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k728AuditBase, self, 6)) + 1);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2035, effect_2035_pp_drain_allstat_steps)
SKILL_EFFECT(728, effect_728_boost_gate_round_end_drain)
