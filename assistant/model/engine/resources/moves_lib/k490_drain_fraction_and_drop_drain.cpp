 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k178AuditBase = 1000178000;    
constexpr int k2171AuditBase = 1021710000;   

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

}   

 
 
 
 
 
 
 
EffectResult effect_178_damage_fraction_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 178, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 178, args,
                     "178 布局=[owner,opp,denom_base,denom_same]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom_base = args.int_args[2];
    const int denom_same = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     178, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom_base > 0 && denom_same > 0, 178, args,
                     "需要 两档分母 > 0（在位即消费，禁缺省改默认）");

    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 0), denom_base);
    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 1), denom_same);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }

     
    const bool same_element = ctx->getPet(owner).elementalAttributes[0]
                              == ctx->getPet(opp).elementalAttributes[0];
    const int denom = same_element ? denom_same : denom_base;
    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 2), same_element ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 3), 0);    
    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 4), 0);    
    bump_use_count(ctx, k178AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k178AuditBase, owner, 9), 0);

    auto on_take_damage = [owner, opp, denom](BattleContext* c, const BattleEvent& ev) {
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
        set_storage_int_local(c, audit_key(k178AuditBase, owner, 3), base);
        set_storage_int_local(c, audit_key(k178AuditBase, owner, 5),
                              storage_int_local(c, audit_key(k178AuditBase, owner, 5), 0) + 1);
        const int drain = base / denom;    
        if (drain <= 0) {
            set_storage_int_local(c, audit_key(k178AuditBase, owner, 4), 0);
            return;
        }
        const int hp0 = c->getPet(owner).hp;
        if (g_core && g_core->heal_amount) {
            (void)g_core->heal_amount(c, owner, drain);
        }
        set_storage_int_local(c, audit_key(k178AuditBase, owner, 4),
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

 
 
 
 
 
 
 
EffectResult effect_2171_drop_level_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2171, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2171, args,
                     "2171 布局=[owner,opp,amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2171, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 2171, args, "需要 amount > 0（在位即消费，禁 >0 改默认）");

    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 0), amount);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }

     
    int drop_levels = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            drop_levels -= ctx->ability_levels[owner][i];
        }
    }
     
    bool foe_boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            foe_boosted = true;
            break;
        }
    }
    int drain = drop_levels * amount;
    if (foe_boosted) {
        drain *= 2;
    }
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 1), drop_levels);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 2), foe_boosted ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 3), drain);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 4), 0);    
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 6), 0);    
    bump_use_count(ctx, k2171AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 9), 0);
    if (drain <= 0) {
        return EffectResult::kOk;    
    }
    const int opp_hp0 = ctx->getPet(opp).hp;
    const int owner_hp0 = ctx->getPet(owner).hp;
    (void)g_core->drain_hp_amount(ctx, owner, opp, drain);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 6),
                          opp_hp0 - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key(k2171AuditBase, owner, 4),
                          ctx->getPet(owner).hp - owner_hp0);
    return EffectResult::kOk;
}

 
 
 
SKILL_EFFECT(178, effect_178_damage_fraction_drain)
SKILL_EFFECT(2171, effect_2171_drop_level_drain)
