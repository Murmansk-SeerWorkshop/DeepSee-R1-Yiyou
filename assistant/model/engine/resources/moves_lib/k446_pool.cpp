 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int k2080AuditBase = 1020800000;    
constexpr int k1844AuditBase = 1018440000;
constexpr int k1653AuditBase = 1016530000;
constexpr int k1972AuditBase = 1019720000;
constexpr int k1835AuditBase = 1018350000;
constexpr int k2308AuditBase = 1023080000;

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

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

 
 
int k446_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return 0;
    }
    constexpr int kN = 5;    
    int slots[kN] = {0, 1, 2, 3, 4};
    for (int i = kN - 1; i > 0; --i) {
        const int j = choose_skill_range(*ctx, 2308, 0, actor, target, 0, i);
        std::swap(slots[i], slots[j]);
    }
    int zeroed = 0;
    for (int k = 0; k < want && k < kN; ++k) {
        if (g_core->pp_zero_slot(ctx, target, slots[k], actor) == PpReduceResult::SUCCESS) {
            ++zeroed;
        }
    }
    return zeroed;
}

 
int k446_opp_dead_reserve_count(BattleContext* ctx, int opp) {
    const auto& pets = ctx->seerRobot[opp].elfPets;
    const int n = static_cast<int>(pets.size()) < 6 ? static_cast<int>(pets.size()) : 6;
    int dead = 0;
    for (int i = 0; i < n; ++i) {
        if (i == ctx->on_stage[opp]) {
            continue;    
        }
        if (pets[i].id > 0 && pets[i].hp <= 0 && !ctx->is_vanished(opp, i)) {
            ++dead;
        }
    }
    return dead;
}

}   

 
 
 
 
 
 
 
EffectResult effect_2080_shield_power_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2080, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2080, args,
                     "2080 布局=[owner,opp,pct]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2080, args, "需要 owner ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 0), pct);
     
    if (pct <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    ElfPet& me = ctx->getPet(owner);
    const int shield_pts = me.shield_bank_.total();
    const bool has_shield = !me.shield_bank_.empty();
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 1), has_shield ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 2), shield_pts);
    if (!has_shield) {
        set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 4), 0);    
        set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 9), 0);    
        return EffectResult::kOk;
    }
     
     
    auto& view = ctx->ws.skill_power_view[owner];
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 3), view.value);
    if (view.value <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    const int after = checked_pct_mul(view.value, pct, "2080 威力提升乘区");
    view = after;    
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 4), view.value);
    set_storage_int_local(ctx, audit_key_of(k2080AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(2080, effect_2080_shield_power_amp)

 
 
 
 
 
 
 
EffectResult effect_1844_pink_opp_lost_pct(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1844, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1844, args,
                     "1844 布局=[owner,opp,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1844,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 0), pct);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    const int lost = max_hp_of(ctx, opp) - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 1), lost);
    if (lost <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    if (pct <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
     
    const int amount = checked_pct_mul(lost, pct - 100, "1844 已损失体力百分比乘区");
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 2), amount);
    const int hp_before = ctx->getPet(opp).hp;
     
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 3),
                          hp_before - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key_of(k1844AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1844, effect_1844_pink_opp_lost_pct)

 
 
 
 
 
 
EffectResult effect_1653_residual_steps_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1653, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1653, args,
                     "1653 布局=[owner,opp,step_pct,fixed]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int step_pct = args.int_args[2];
    const int fixed = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1653,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 0), step_pct);
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 1), fixed);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (step_pct <= 0 || fixed <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
     
     
    const int max_hp = max_hp_of(ctx, opp);
    const int hp_now = ctx->getPet(opp).hp;
    const int steps = static_cast<int>(
        (static_cast<int64_t>(hp_now) * 100) / (static_cast<int64_t>(max_hp) * step_pct));
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 2), steps);
    const int amount = steps * fixed;    
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 3), amount);
    if (steps <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    const int hp_before = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 4),
                          hp_before - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key_of(k1653AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1653, effect_1653_residual_steps_fixed)

 
 
 
 
 
EffectResult effect_1972_dead_reserve_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1972, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1972, args,
                     "1972 布局=[owner,opp,fixed]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1972,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 0), fixed);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    const int dead = k446_opp_dead_reserve_count(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 1), dead);
    if (dead <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    if (fixed <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
    const int amount = dead * fixed;    
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 2), amount);
    const int hp_before = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 3),
                          hp_before - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key_of(k1972AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1972, effect_1972_dead_reserve_fixed)

 
 
 
 
 
 
EffectResult effect_1835_opp_all_stats_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1835, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1835, args,
                     "1835 布局=[owner,opp,delta]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int delta = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1835,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 0), delta);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_change) {
        set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (delta == 0) {
        set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    int called = 0;
    int changed = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int before = ctx->ability_levels[opp][i];
        (void)g_core->stat_change(ctx, opp, i, delta);
        ++called;
        const int after = ctx->ability_levels[opp][i];
        if (after != before) {
            ++changed;    
        }
    }
    set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 1), called);
    set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 2), changed);
    set_storage_int_local(ctx, audit_key_of(k1835AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1835, effect_1835_opp_all_stats_up)

 
 
 
 
 
 
EffectResult effect_2308_crit_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2308, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2308, args,
                     "2308 布局=[owner,opp,slots]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 2308,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 0), slots);
     
    const int crit = ctx->crit_happened[owner] ? 1 : 0;
    set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 1), crit);
    if (!crit) {
        set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->pp_zero_slot) {
        set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    if (slots <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 2),
                          k446_zero_random_pp_slots(ctx, opp, slots, owner));
    set_storage_int_local(ctx, audit_key_of(k2308AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(2308, effect_2308_crit_pp_zero)
