 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k674AuditBase = 1000674000;    
constexpr int k634AuditBase = 1000634000;    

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

void bump_use_count(BattleContext* ctx, int base, int owner) {
    set_storage_int_local(ctx, audit_key(base, owner, 8),
                          storage_int_local(ctx, audit_key(base, owner, 8), 0) + 1);
}

 
 
void k470_register_after_action_once(BattleContext* ctx, int owner, int effect_id,
                                     std::vector<int> payload, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, effect_id,  1, payload, fn);
    }
}

}   

 
 
 
 
 
 
namespace {

 
 
EffectResult k470_674_attack_end_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 3), 0);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 3), 0);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 2), 1);
    const int hp0 = ctx->getPet(owner).hp;
    if (g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, amount);
    }
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 3),
                          ctx->getPet(owner).hp - hp0);
    return EffectResult::kOk;
}

}   

EffectResult effect_674_attack_end_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 674, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 674, args,
                     "674 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     674, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 674, args, "需要 n > 0");

    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 0), amount);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    k470_register_after_action_once(ctx, owner, 674, {owner, opp, amount},
                                    &k470_674_attack_end_heal_tick);
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 1), 1);
     
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 2), 0);
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 3), 0);
    bump_use_count(ctx, k674AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k674AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
EffectResult effect_634_hp_compare_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 634, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 634, args,
                     "634 布局=[owner,opp,code,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     634, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 634, args, "需要 pct > 0（在位即消费，禁 >0 改默认）");
    EFFECT_ARG_GUARD(code == 0 || code == 1, 634, args,
                     "需要 code ∈ {0=低于,1=高于}（634 自证表，勿跨模板复用 606 映射）");

    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 0), code);
    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 1), pct);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }

     
    const int mine = ctx->getPet(owner).hp;
    const int theirs = ctx->getPet(opp).hp;
    bool gate_open = false;
    if (code == 0) {
        gate_open = mine < theirs;     
    } else if (code == 1) {
        gate_open = mine > theirs;     
    }
    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 2), gate_open ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 3), 0);    
    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 4), 0);    
    bump_use_count(ctx, k634AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k634AuditBase, owner, 9), 0);
    if (!gate_open) {
        return EffectResult::kOk;    
    }

     
     
    auto on_take_damage = [owner, opp, pct](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.type != EventType::EVENT_TAKE_DAMAGE) {
            return;
        }
         
         
        if (ev.actor != owner || ev.target != opp) {
            return;
        }
        if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
            return;
        }
        if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
            && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
            return;
        }
         
        if (c->getPet(owner).hp <= 0) {
            return;
        }
        const int base = ev.amount;    
        if (base <= 0) {
            return;
        }
        const int drain = base * pct / 100;
        set_storage_int_local(c, audit_key(k634AuditBase, owner, 3), base);
        set_storage_int_local(c, audit_key(k634AuditBase, owner, 5),
                              storage_int_local(c, audit_key(k634AuditBase, owner, 5), 0) + 1);
        if (drain <= 0) {
            set_storage_int_local(c, audit_key(k634AuditBase, owner, 4), 0);
            return;
        }
        const int hp0 = c->getPet(owner).hp;
        if (g_core && g_core->heal_amount) {
            (void)g_core->heal_amount(c, owner, drain);
        }
        set_storage_int_local(c, audit_key(k634AuditBase, owner, 4),
                              c->getPet(owner).hp - hp0);
    };
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
         1,    
         true, std::move(on_take_damage),
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[owner]);    
    return EffectResult::kOk;
}

 
 
 
SKILL_EFFECT(674, effect_674_attack_end_heal)
SKILL_EFFECT(634, effect_634_hp_compare_drain)
