 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k558AuditBase  = 1005580000;    
constexpr int k1540AuditBase = 1015400000;    
constexpr int k1448AuditBase = 1014480000;    
constexpr int k1773AuditBase = 1017730000;    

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

 
void k442_count_boost_drop(const BattleContext* ctx, int side, int& boost_kinds,
                           int& drop_kinds) {
    boost_kinds = 0;
    drop_kinds = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[side][i];
        if (lv > 0) {
            ++boost_kinds;
        } else if (lv < 0) {
            ++drop_kinds;
        }
    }
}

 
 
 
 
 
EffectResult effect_558_clean_self_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 558, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 558, args,
                     "558 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     558, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 558, args, "需要 n > 0");

    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 0), amount);
    int boost_kinds = 0;
    int drop_kinds = 0;
    k442_count_boost_drop(ctx, owner, boost_kinds, drop_kinds);
    set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 1), boost_kinds);
    set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 2), drop_kinds);
    if (boost_kinds != 0 || drop_kinds != 0) {
         
        set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 4), 0);
    } else {
         
        set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 3), 1);
        const int hp0 = ctx->getPet(owner).hp;
        (void)g_core->heal_amount(ctx, owner, amount);
        set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 4),
                              ctx->getPet(owner).hp - hp0);
    }
    bump_use_count(ctx, k558AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k558AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1540_hp_high_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1540, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1540, args,
                     "1540 布局=[owner,opp,denom,amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1540, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && amount > 0, 1540, args, "需要 {0}/{1} > 0");

    if (!g_core || !g_core->fixed_damage || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 0), denom);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 1), amount);
    const int threshold = max_hp_of(ctx, owner) / denom;
    const bool gate_open = ctx->getPet(owner).hp > threshold;    
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 2), gate_open ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 3), 0);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 4), 0);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 5), 0);
    if (!gate_open) {
        bump_use_count(ctx, k1540AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
     
     
     
     
    if (g_core->has_active_anomaly(ctx, owner,
                                   static_cast<int>(AbnormalStatusId::Submission))) {
        set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 6), 1);
        bump_use_count(ctx, k1540AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 3), amount);
    const int before = ctx->getPet(opp).hp;
    const int self_hp0 = ctx->getPet(owner).hp;
    (void)g_core->drain_hp_amount(ctx, owner, opp, amount);
    const int dealt = before - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 4), dealt);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 5),
                          ctx->getPet(owner).hp - self_hp0);
    bump_use_count(ctx, k1540AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1540AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1448_hp_low_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1448, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1448, args,
                     "1448 布局=[owner,opp,denom,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1448, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && pct > 0, 1448, args, "需要 {0}/{1} > 0");

    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 0), denom);
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 1), pct);
    const int threshold = max_hp_of(ctx, owner) / denom;
    const int hp = ctx->getPet(owner).hp;
    const bool gate_open = hp < threshold;    
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 2), gate_open ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 3), threshold);
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 4), hp);
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 5), 0);
    if (gate_open) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
        set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 5),
                              storage_int_local(ctx, audit_key(k1448AuditBase, owner, 5), 0) + 1);
    }
    bump_use_count(ctx, k1448AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1448AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1773_drop_sum_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1773, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1773, args,
                     "1773 布局=[owner,opp,mult]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int mult = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1773, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(mult > 0, 1773, args, "需要 {0} > 0");

    if (!g_core || !g_core->fixed_damage) {
        set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 0), mult);
    int self_sum = 0;
    int opp_sum = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            self_sum += -ctx->ability_levels[owner][i];
        }
        if (ctx->ability_levels[opp][i] < 0) {
            opp_sum += -ctx->ability_levels[opp][i];
        }
    }
    const int total = self_sum + opp_sum;
    const int dmg = total * mult;
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 1), self_sum);
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 2), opp_sum);
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 3), total);
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 4), dmg);
    if (dmg > 0) {
        (void)g_core->fixed_damage(ctx, opp, dmg);
    }
    bump_use_count(ctx, k1773AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1773AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(558, effect_558_clean_self_heal)
SKILL_EFFECT(1540, effect_1540_hp_high_drain)
SKILL_EFFECT(1448, effect_1448_hp_low_amp)
SKILL_EFFECT(1773, effect_1773_drop_sum_fixed)
