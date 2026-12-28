 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1446AuditBase = 1014460000;    
constexpr int k658AuditBase  = 1000658000;    
constexpr int kSourceHood = 1446;             

inline int audit_key(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

void erase_storage_local(BattleContext* ctx, int key) { ctx->plugin_storage.erase(key); }

void bump_use_count(BattleContext* ctx, int base, int owner) {
    set_storage_int_local(ctx, audit_key(base, owner, 8),
                          storage_int_local(ctx, audit_key(base, owner, 8), 0) + 1);
}

 
 
 
 
 
 
 
EffectResult effect_1446_hood_break_all_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1446, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1446, args,
                     "1446 布局=[owner,target,罩点,降级]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int hood = args.int_args[2];
    const int drop = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1446,
                     args, "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 2), hood);
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 3), drop);
    bump_use_count(ctx, k1446AuditBase, self);
    if (hood <= 0 || drop <= 0) {
         
        set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_drop) {
        set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 9), 2);
        return EffectResult::kOk;
    }
     
     
    const int before = ctx->getPet(self).hood_bank_.quantity_of(kSourceHood);
    ctx->getPet(self).hood_bank_.add( 0, hood,  kSourceHood,
                                      0);
    const int after = ctx->getPet(self).hood_bank_.quantity_of(kSourceHood);
    if (after == before) {
         
        set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 9), 4);
        return EffectResult::kOk;
    }
     
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 0), 1);
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 1), ctx->on_stage[self]);
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 4), 0);    
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 5), 0);
    set_storage_int_local(ctx, audit_key(k1446AuditBase, self, 9), 0);

    auto on_shield_broken = [self, stage = ctx->watcher_valid_id[self]](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.target != self || !g_core || !g_core->stat_drop) {
            return;
        }
        const int armed_key = audit_key(k1446AuditBase, self, 0);
        if (storage_int_local(c, armed_key, 0) != 1) {
            return;    
        }
         
        if (c->on_stage[self] != storage_int_local(c, audit_key(k1446AuditBase, self, 1), -1)) {
            set_storage_int_local(c, audit_key(k1446AuditBase, self, 9), 3);
            return;
        }
        if (stage != c->watcher_valid_id[self]) return;
         
        if (c->getPet(self).hood_bank_.quantity_of(kSourceHood) != 0) {
            return;
        }
        erase_storage_local(c, armed_key);    
        const int opp = 1 - self;
        set_storage_int_local(c, audit_key(k1446AuditBase, self, 4),
                              storage_int_local(c, audit_key(k1446AuditBase, self, 4), 0) + 1);
        set_storage_int_local(c, audit_key(k1446AuditBase, self, 5), c->roundCount);
        if (c->getPet(opp).hp <= 0) {
            return;    
        }
        const int drop = storage_int_local(c, audit_key(k1446AuditBase, self, 3), 0);
         
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(c, opp, i, drop, self);
        }
    };
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, self, ctx->roundCount,
         0,    
         false, std::move(on_shield_broken),
        WatcherScope::TEAM,
         ctx->watcher_valid_id[self]);    
    return EffectResult::kOk;
}

 
 
 
 
EffectResult k478_658_feedback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int pending_key = audit_key(k658AuditBase, self, 3);
    const int base = storage_int_local(ctx, pending_key, -1);
    if (base < 0 || !g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 7);    
        return EffectResult::kOk;
    }
    erase_storage_local(ctx, pending_key);    
    if (ctx->getPet(self).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 5);
        return EffectResult::kOk;    
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 6);
        return EffectResult::kOk;    
    }
    const int reflect = base * pct / 100;    
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 4), reflect);
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 5),
                          storage_int_local(ctx, audit_key(k658AuditBase, self, 5), 0) + 1);
    if (reflect > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, reflect, DamageKind::FIXED, self);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_658_hit_feedback_stance(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 658, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 658, args,
                     "658 布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 658,
                     args, "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 0), pct);
    bump_use_count(ctx, k658AuditBase, self);
    if (pct <= 0) {
         
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 2);
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 3);
        return EffectResult::kOk;
    }
     
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 1), 1);
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 2), ctx->on_stage[self]);
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 3), -1);    
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 4), 0);
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 6), 0);    
    set_storage_int_local(ctx, audit_key(k658AuditBase, self, 9), 0);

    auto on_take_damage = [self, opp, pct](BattleContext* c, const BattleEvent& ev) {
        if (!c) {
            return;
        }
         
        if (ev.target != self || ev.actor != opp) {
            return;
        }
        if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
            return;
        }
        if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
            && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
            return;
        }
        const int armed_key = audit_key(k658AuditBase, self, 1);
        if (storage_int_local(c, armed_key, 0) != 1) {
            return;    
        }
         
        if (c->on_stage[self] != storage_int_local(c, audit_key(k658AuditBase, self, 2), -1)) {
            set_storage_int_local(c, audit_key(k658AuditBase, self, 9), 4);
            return;
        }
        const int base = ev.amount;    
        if (base <= 0) {
            return;
        }
         
        erase_storage_local(c, armed_key);
        set_storage_int_local(c, audit_key(k658AuditBase, self, 3), base);
        set_storage_int_local(c, audit_key(k658AuditBase, self, 6),
                              storage_int_local(c, audit_key(k658AuditBase, self, 6), 0) + 1);
         
         
        for (const State st :
             {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
            Effect e(658, 0, opp,  2, EffectArgs({self, opp, pct}),
                     &k478_658_feedback_tick);
            auto ce = std::make_unique<ContinuousEffect>(e, st, opp,  2,
                                                          c->roundCount);
            ce->source_id_ = 658;
            c->register_skill_effect(st, opp, std::move(ce));
        }
    };
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,
         0,    
         false, std::move(on_take_damage),
        WatcherScope::TEAM,
         ctx->watcher_valid_id[self]);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1446, effect_1446_hood_break_all_drop)
SKILL_EFFECT(658, effect_658_hit_feedback_stance)
