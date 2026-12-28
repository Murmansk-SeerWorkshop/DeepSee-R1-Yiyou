 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdint>
#include <limits>
#include <numerical-calculation/calculation.h>

namespace {

 
constexpr int k1851AuditBase = 1018510000;    
constexpr int k2010AuditBase = 1020100000;    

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

 
 
const std::vector<int>& k495_control_pool() {
    static const std::vector<int> pool{
        0,    
        6,    
        7,    
        8,    
        9,    
        15,   
        19,   
        22,   
        23,   
        27,   
        39,   
        40,   
        41,   
    };
    return pool;
}

 
int k495_round_effect_entry_count(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const int epoch = ctx->round_effect_valid_id[side];
    int hits = 0;
    const auto scan = [&](const TimedBucket& bucket) {
        for (const auto& [state, per_player] : bucket.all()) {
            (void)state;
            for (const auto& [key, effect] : per_player[side]) {
                (void)key;
                if (!effect) {
                    continue;
                }
                if (!effect->isRoundEffect() || effect->isActionOneShot()) {
                    continue;    
                }
                if (effect->isExpired(ctx->roundCount)) {
                    continue;    
                }
                if (effect->scope_ == EffectScope::ON_STAGE
                    && effect->valid_id_ != epoch) {
                    continue;    
                }
                ++hits;
            }
        }
    };
    scan(ctx->skills_effects);
    scan(ctx->soul_mark_effects);
    scan(ctx->suit_effects);
    scan(ctx->passive_effects);
    scan(ctx->updater_effects);
    return hits;
}

 
bool k495_has_round_ticket(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (const RuleTicket& t : ctx->rule_center_.entries()) {
        if (!t.is_round_type()) {
            continue;
        }
        if (!t.breakable && is_undeletable_category(t.category)) {
            continue;    
        }
        if (ctx->rule_center_.is_expired(t, ctx->roundCount)) {
            continue;    
        }
        if (ctx->rule_center_.round_side(t) == side) {
            return true;
        }
    }
    return false;
}

 
bool k495_has_boost(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

int k495_boost_slot_count(const BattleContext* ctx, int side) {
    int n = 0;
    if (!ctx || side < 0 || side > 1) {
        return n;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
 

 
EffectResult effect_1851_dual_gate_random_control(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1851, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1851, args,
                     "1851 布局=[owner,target,概率%,种数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int kinds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1851,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 3), chance);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 4), kinds);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 8), ctx->roundCount);
     
     
     
    if (chance < 0 || kinds < 0) {
        set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 5);
        return EffectResult::kOk;
    }
     
    const int bucket_hits = k495_round_effect_entry_count(ctx, self);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 0), bucket_hits);
    if (bucket_hits > 0) {
        set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 1);
        return EffectResult::kOk;    
    }
    const bool ticket = k495_has_round_ticket(ctx, self);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 2), ticket ? 1 : 0);
    if (ticket) {
        set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 2);
        return EffectResult::kOk;    
    }
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 1),
                          k495_boost_slot_count(ctx, self));
    if (k495_has_boost(ctx, self)) {
        set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 3);
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 4);
        return EffectResult::kOk;
    }
     
    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, opp, k495_control_pool(), kinds, chance,  self, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 5), r.requested);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 6), r.rolled);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 7), r.landed);
    set_storage_int_local(ctx, audit_key_of(k1851AuditBase, self, 9), 0);
    return EffectResult::kOk;
}

 
 
 

 
EffectResult effect_2010_shield_scaled_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2010, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2010, args,
                     "2010 布局=[owner,target,护盾档位,倍数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int mult = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2010,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 0), threshold);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 1), mult);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 7), ctx->roundCount);
     
    if (threshold <= 0 || mult < 0) {
        set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 5);
        return EffectResult::kOk;
    }
     
    const bool is_attack = executed_skill_is_attack(ctx, self);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 8), is_attack ? 1 : 0);
    if (!is_attack) {
        set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[self];
    if (view.value < 0) {
        set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 2);
        return EffectResult::kOk;    
    }
     
     
    const int shield = ctx->getPet(opp).shield_bank_.total();
    const int count = shield / threshold;    
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 2), shield);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 3), count);
    if (count <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 3);
        return EffectResult::kOk;    
    }
    const int64_t pct64 = static_cast<int64_t>(count) * mult * 100;
    if (pct64 > std::numeric_limits<int>::max() - 100) {
        set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 4);
        ctx->report_effect_arg_fault(2010, args.int_args, args.int_count,
                                     "2010 倍率 pct 溢出 int 域（非官方参数域）");
        return EffectResult::kOk;
    }
    const int pct = static_cast<int>(pct64);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 5), view.value);
     
     
    view = checked_pct_mul(view.value, pct, "effect_2010");
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 4), pct);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 6), view.value);
    set_storage_int_local(ctx, audit_key_of(k2010AuditBase, self, 9), 0);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1851, effect_1851_dual_gate_random_control)
SKILL_EFFECT(2010, effect_2010_shield_scaled_amp)
