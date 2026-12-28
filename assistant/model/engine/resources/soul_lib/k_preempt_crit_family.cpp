 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
bool armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(storage_key);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(storage_key, int{-1}).first;
    }
    int* armed_epoch = std::any_cast<int>(&it->second);
    if (!armed_epoch) {
        return true;
    }
    if (*armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    *armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 

EffectResult soulmark_284_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 284)) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 284 * 100 + 1)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->stat_drop) {
        g_core->stat_drop(ctx, ctx->opponent(owner),  5, 1, owner);
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_282_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 282 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 282);
    const int pct = db_at(row, 0, row.monster_id == 2516 ? 20 : -1);
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 282)) {
                return;
            }
             
            if (d.attackerId < 0 || c->ws.preemptive_level[d.attackerId] <= 0) {
                return;
            }
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

 

EffectResult soulmark_283_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 283 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 283);
    const int pct = db_at(row, 0, row.monster_id == 2524 ? 10 : -1);
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::AMP, owner, DamageEffectCategory::AMP,
        [owner, pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!d.isCrit) {
                return;    
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 283)) {
                return;
            }
            d.addPct += pct;
            d.final = d.final * (100 + pct) / 100;
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(284, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_284_enter,
                    false,  true)});
SOUL_PROGRAM(282, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_282_arm,
                    false,  true)});
SOUL_PROGRAM(283, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_283_arm,
                    false,  true)});
