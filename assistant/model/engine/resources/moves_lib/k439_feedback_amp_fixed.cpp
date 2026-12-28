 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "feedback_reset.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1498AuditBase = 1014980000;    
constexpr int k1134AuditBase = 1011340000;    
constexpr int k1359AuditBase = 1013590000;    
constexpr int k1771AuditBase = 1017710000;    
constexpr int k1146AuditBase = 1011460000;    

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

 
std::vector<int> k439_pool_named_four() {
    return {static_cast<int>(AbnormalStatusId::Burn),         
            static_cast<int>(AbnormalStatusId::Frostbite),    
            static_cast<int>(AbnormalStatusId::Blind),        
            static_cast<int>(AbnormalStatusId::Distraction)}; 
}

 
 
int k439_attach_and_audit(BattleContext* ctx, int owner, int opp, int audit_base,
                          const std::vector<int>& pool, int kinds) {
    bool before[kOfficialAbnormalStatusSlotCount] = {};
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        before[id] = g_core->has_active_anomaly(ctx, opp, id);
    }

    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, opp, pool, kinds,  100, owner, ChanceSource::Skill);

    set_storage_int_local(ctx, audit_key(audit_base, owner, 0), kinds);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 1), r.requested);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 2), r.rolled);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 3), r.landed);
    for (int s = 4; s <= 7; ++s) {
        set_storage_int_local(ctx, audit_key(audit_base, owner, s), -1);
    }
    int filled = 4;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId && filled <= 7; ++id) {
        if (!before[id] && g_core->has_active_anomaly(ctx, opp, id)) {
            set_storage_int_local(ctx, audit_key(audit_base, owner, filled), id);
            ++filled;
        }
    }
    set_storage_int_local(ctx, audit_key(audit_base, owner, 8),
                          storage_int_local(ctx, audit_key(audit_base, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 9), 0);    
    return r.landed;
}

 
int k439_count_boost_states(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
int k439_mirror_drops(BattleContext* ctx, int owner, int opp, int audit_base,
                      bool locked) {
    set_storage_int_local(ctx, audit_key(audit_base, owner, 4), locked ? 1 : 0);
     
    int neg_slots[6];
    int neg_lvl[6];
    int neg_count = 0;
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            neg_slots[neg_count] = i;
            neg_lvl[neg_count] = ctx->ability_levels[owner][i];
            ++neg_count;
        }
    }
    set_storage_int_local(ctx, audit_key(audit_base, owner, 1), neg_count);
    if (locked) {
         
         
        set_storage_int_local(ctx, audit_key(audit_base, owner, 2), 0);
        return 0;
    }
    int landed = 0;
    for (int i = 0; i < neg_count; ++i) {
         
         
        if (g_core->stat_drop(ctx, opp, neg_slots[i], -neg_lvl[i], owner) ==
            StatDropResult::SUCCESS) {
            ++landed;
        }
    }
    set_storage_int_local(ctx, audit_key(audit_base, owner, 2), landed);
    return landed;
}

}   

 
 
 
 
 
 
 
EffectResult effect_1498_named_four_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1498, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1498, args,
                     "1498 布局=[owner,opp,种数,回合,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    const int rounds = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1498, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds > 0 && rounds > 0, 1498, args, "需要 种数/回合 > 0");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    const int landed = k439_attach_and_audit(ctx, owner, opp, k1498AuditBase,
                                             k439_pool_named_four(), kinds);
    if (landed != 0) {
         
        set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 10), 0);
        set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 11), 0);
        set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 12), 0);
        return EffectResult::kOk;
    }
     
    set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 10), 1);
    set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 11), rounds);
    set_storage_int_local(ctx, audit_key(k1498AuditBase, owner, 12), pct);
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1498, rounds,
                                      {owner, opp, pct}, &effect_set_damage_amp);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1134_feedback_fail_allstats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1134, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1134, args,
                     "1134 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int n = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1134, args, "需要 owner/opp ∈ {0,1}");

    if (!g_core || !g_core->stat_drop || !g_core->clear_stat_drops) {
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 0), n);
    const int landed = k439_mirror_drops(ctx, owner, opp, k1134AuditBase, false);
    if (landed > 0) {
         
        finish_drop_feedback(ctx, owner, true);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 3), 1);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 5), 1);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 6), 0);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 7), 0);
    } else {
         
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 3), 2);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 5), 0);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 6), 1);
        set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 7), 0);
        all_stats_up(ctx, owner, n);
    }
    set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key(k1134AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(k1134AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1359_feedback_success_allstats(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1359, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1359, args,
                     "1359 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int n = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1359, args, "需要 owner/opp ∈ {0,1}");

    if (!g_core || !g_core->stat_drop || !g_core->clear_stat_drops) {
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 0), n);
     
    const int landed = k439_mirror_drops(ctx, owner, opp, k1359AuditBase, false);
    if (landed > 0) {
         
        if (ctx->is_immune(owner, ImmunityType::STAT_DROP_LOCK, ctx->currentState)) {
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                const int level = ctx->ability_level(owner, i);
                if (level < 0) g_core->stat_change(ctx, owner, i, -level);
            }
        } else {
            g_core->clear_stat_drops(ctx, owner);
        }
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 3), 1);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 5), 1);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 6), 0);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 7), 0);
        all_stats_up(ctx, owner, n);
    } else {
         
        const int cleared = g_core->clear_stat_drops(ctx, owner);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 3), 2);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 5), 0);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 6), 1);
        set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 7), cleared > 0 ? 1 : 0);
    }
    set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key(k1359AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(k1359AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1771_reversal_lock_drops(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1771, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1771, args,
                     "1771 布局=[owner,opp,rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1771, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1771, args, "需要 回合 > 0");

    if (!g_core || !g_core->stat_boost_reversal) {
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 0), rounds);
    const StatReversalResult r = g_core->stat_boost_reversal(ctx, opp);
    set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 1),
                          r == StatReversalResult::REVERSED ? 1
                          : r == StatReversalResult::NOTHING ? 2
                                                             : 3  );
    if (r != StatReversalResult::REVERSED) {
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 3), 0);
    } else {
         
        ctx->grant_immunity(opp, ImmunityType::STAT_DROP_LOCK, coverage_all(),
                             0,  rounds,
                             0,  false,
                            EffectScope::ON_STAGE,  0,
                             1771);
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 2), 1);
        set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 3), rounds);
    }
    set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key(k1771AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(k1771AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1146_boost_count_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1146, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1146, args,
                     "1146 布局=[owner,opp,per,amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int per = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1146, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(per > 0 && amount > 0, 1146, args, "需要 {0}/{1} > 0");

    if (!g_core || !g_core->fixed_damage) {
        set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 0), per);
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 1), amount);
    const int self_n = k439_count_boost_states(ctx, owner);
    const int opp_n = k439_count_boost_states(ctx, opp);
    const int total = self_n + opp_n;
    const int dmg = (total / per) * amount;
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 2), self_n);
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 3), opp_n);
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 4), total);
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 5), dmg);
    if (dmg > 0) {
        (void)g_core->fixed_damage(ctx, opp, dmg);
    }
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key(k1146AuditBase, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(k1146AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1498, effect_1498_named_four_amp)
SKILL_EFFECT(1134, effect_1134_feedback_fail_allstats)
SKILL_EFFECT(1359, effect_1359_feedback_success_allstats)
SKILL_EFFECT(1771, effect_1771_reversal_lock_drops)
SKILL_EFFECT(1146, effect_1146_boost_count_fixed)
