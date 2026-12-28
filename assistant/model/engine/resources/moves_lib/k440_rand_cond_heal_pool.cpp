 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k75AuditBase = 1000750000;     
constexpr int k734AuditBase = 1007340000;    
constexpr int k737AuditBase = 1007370000;    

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

 
 
std::vector<int> k440_pool_named_three() {
    return {static_cast<int>(AbnormalStatusId::Paralysis),    
            static_cast<int>(AbnormalStatusId::Sleep),        
            static_cast<int>(AbnormalStatusId::Fear)};        
}

 
 
void k440_register_after_action(BattleContext* ctx, int owner, int effect_id, int rounds,
                                std::vector<int> payload, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, effect_id, rounds, payload, fn);
    }
}

}   

 
 
 
 
 
EffectResult effect_75_rand_fear_sleep_paralysis(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 75, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 75, args,
                     "75 布局=[owner,opp]（零参宏）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     75, args, "需要 owner/opp ∈ {0,1}");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    constexpr int kDeclaredP = 30;    
    bool before[kOfficialAbnormalStatusSlotCount] = {};
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        before[id] = g_core->has_active_anomaly(ctx, opp, id);
    }
    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, opp, k440_pool_named_three(),  1,  kDeclaredP,
        owner, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 0), kDeclaredP);
    set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 1), r.requested);
    set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 2), r.rolled);
    set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 3), r.landed);
    for (int s = 4; s <= 6; ++s) {
        set_storage_int_local(ctx, audit_key(k75AuditBase, owner, s), -1);
    }
    int filled = 4;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId && filled <= 6; ++id) {
        if (!before[id] && g_core->has_active_anomaly(ctx, opp, id)) {
            set_storage_int_local(ctx, audit_key(k75AuditBase, owner, filled), id);
            ++filled;
        }
    }
    bump_use_count(ctx, k75AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k75AuditBase, owner, 9), 0);    
    return EffectResult::kOk;
}

 
 
 
 
 
namespace {

 
 
EffectResult k440_737_fallback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int max_hp = ctx->getPet(opp).numericalBase[NumericalPropertyIndex::HP];
    const int amount = max_hp / denom;
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 5), 1);
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 6), amount);
    if (amount > 0 && g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, amount);
    }
    return EffectResult::kOk;
}

}   

EffectResult effect_737_anomaly_roundend_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 737, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 737, args,
                     "737 布局=[owner,opp,P,异常码,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     737, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0 && denom > 0, 737, args, "需要 P/分母 > 0");

    if (!g_core || !g_core->apply_anomaly_checked || !g_core->fixed_damage) {
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 0), pct);
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 1), anomaly);
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 2), denom);
     
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, pct, ChanceSource::Skill);
    const bool landed = anomaly_triggered(r);
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 3), landed ? 1 : 0);
    if (landed) {
         
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 4), 0);
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 5), 0);
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 6), 0);
    } else {
         
        k440_register_after_action(ctx, owner, 737,  1, {owner, opp, denom},
                                   &k440_737_fallback_tick);
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 4), 1);
         
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 5), 0);
        set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 6), 0);
    }
    bump_use_count(ctx, k737AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k737AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_734_clean_foe_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 734, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 734, args,
                     "734 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     734, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 734, args, "需要 n > 0");

    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 0), amount);
    int boost_kinds = 0;
    int drop_kinds = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[opp][i];
        if (lv > 0) {
            ++boost_kinds;
        } else if (lv < 0) {
            ++drop_kinds;
        }
    }
    set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 1), boost_kinds);
    set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 2), drop_kinds);
    if (boost_kinds != 0 || drop_kinds != 0) {
         
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 4), 0);
    } else {
         
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 3), 1);
        const int hp0 = ctx->getPet(owner).hp;
        (void)g_core->heal_amount(ctx, owner, amount);
        set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 4),
                              ctx->getPet(owner).hp - hp0);
    }
    bump_use_count(ctx, k734AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k734AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(75, effect_75_rand_fear_sleep_paralysis)
SKILL_EFFECT(737, effect_737_anomaly_roundend_fallback)
SKILL_EFFECT(734, effect_734_clean_foe_heal)
