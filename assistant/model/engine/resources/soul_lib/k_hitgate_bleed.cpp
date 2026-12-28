 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 340;
constexpr int kWiredBase = 990376000;       
constexpr int kPendingFlagBase = 990376500;   
constexpr int kAuditPctBase = 990376800;    

 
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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = kWiredBase + kMarkId * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
EffectResult k340_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int threshold = db_at(row, 0, 0);
    if (threshold <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, threshold](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner != owner || d.defenderId != bucket_owner || !d.isRed
                || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            if (d.final < threshold) {
                c->plugin_storage[kPendingFlagBase + owner] = 1;    
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k340_round_end_bleed(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kPendingFlagBase + owner);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(it);    
    const HostRow row = host_row(ctx, a, kMarkId);
    const int bleed_code = db_at(row, 2, 0);
    const int bleed_pct = db_at(row, 1, 0);
    if (bleed_code <= 0 || bleed_pct <= 0) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
        ctx, 1 - owner, bleed_code, random_anomaly_duration(), owner, bleed_pct,
        ChanceSource::SoulMark);
     
    ctx->plugin_storage[kAuditPctBase + owner * 2] = bleed_pct;
    ctx->plugin_storage[kAuditPctBase + owner * 2 + 1] = static_cast<int>(res);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k340_arm,
                              false,  true),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k340_round_end_bleed,
                              false,  false)});
