 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1355;
constexpr int kWiredBase = 990378000;         
constexpr int kPpFlagBase = 990378500;        
constexpr int kPreemptFlagBase = 990378600;   
constexpr int kAuditPctBase = 990378800;      

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

bool watcher_wired(BattleContext* ctx, int owner, int slot_no) {
    const int key = kWiredBase + kMarkId * 10 + owner + slot_no;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool has_stat_down(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
EffectResult k1355_arm_break_ice(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner, 0)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int ice_pct = db_at(row, 0, 0);
    if (ice_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, ice_pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner != owner || d.attackerId != owner || !d.isRed
                || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId) || !g_core
                || !g_core->break_round_effects
                || !g_core->apply_anomaly_checked) {
                return;
            }
            if (g_core->break_round_effects(c, 1 - owner)
                != BreakResult::SUCCESS) {
                return;    
            }
            const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
                c, 1 - owner, static_cast<int>(AbnormalStatusId::Icebound),
                random_anomaly_duration(), owner, ice_pct, ChanceSource::SoulMark);
             
            c->plugin_storage[kAuditPctBase + owner * 2] = ice_pct;
            c->plugin_storage[kAuditPctBase + owner * 2 + 1] =
                static_cast<int>(res);
        });
    return EffectResult::kOk;
}

 
EffectResult k1355_arm_pp_zero(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner, 1)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pp_count = db_at(row, 3, 0);
    if (pp_count <= 0 || !g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, pp_count](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner != owner || d.attackerId != owner || !d.isRed
                || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            auto it = c->plugin_storage.find(kPpFlagBase + owner);
            if (it == c->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
                return;    
            }
            int done = 0;
            int guard = 0;
            while (done < pp_count && guard < 100) {
                ++guard;
                 
                const int slot = choose_soul_range(*c, kMarkId, 0, owner, 1 - owner, 0, 4);
                if (g_core->pp_zero_slot(c, 1 - owner, slot, owner)
                    == PpReduceResult::SUCCESS) {
                    ++done;
                }
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k1355_round_start_gates(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kPpFlagBase + owner] =
        has_stat_down(ctx, 1 - owner) ? 1 : 0;        
    ctx->plugin_storage[kPreemptFlagBase + owner] =
        has_stat_down(ctx, owner) ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k1355_fmr_preempt_clear(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kPreemptFlagBase + owner);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int preempt = db_at(row, 2, 0);
    if (preempt > 0) {
        ctx->ws.preemptive_level[owner] += preempt;    
    }
    if (g_core->stat_change) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            const int lv = ctx->ability_levels[owner][i];
            if (lv < 0) {
                (void)g_core->stat_change(ctx, owner, i, -lv);    
            }
        }
    }
    ctx->plugin_storage.erase(it);    
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1355_arm_break_ice,
                              false,  true, SoulScope::STAGE,
                              false),
                       SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1355_arm_pp_zero,
                              false,  true, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_ROUND_START, &k1355_round_start_gates,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT,
                             &k1355_fmr_preempt_clear,
                              false,  false, SoulScope::STAGE,
                              true)});
