 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 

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

 

EffectResult soulmark_7_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 7)) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[1 - owner] = 0.94f;    
    return EffectResult::kOk;
}

 

EffectResult soulmark_725_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 725 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 725);
    const int pct = db_at(row, 0, row.monster_id == 3043 ? 50 : -1);
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 725)) {
                return;
            }
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

EffectResult soulmark_725_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 725)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 725);
    const int pct = db_at(row, 1, row.monster_id == 3043 ? 50 : -1);
    if (pct > 0) {
        ctx->ws.hit_rate_mod[1 - owner] = 1.0f - pct / 100.0f;    
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_1502_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1502)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1502);
    const int speed_up = db_at(row, 0, 1);
    const int dodge_pct = db_at(row, 1, row.monster_id == 3911 ? 50 : -1);
    if (speed_up > 0 && g_core && g_core->stat_change) {
        g_core->stat_change(ctx, owner, kAbilityLevelIndexSpeed, speed_up);
    }
     
    if (dodge_pct > 0 && ctx->ws.view_levels[owner][kAbilityLevelIndexSpeed] > 0) {
        ctx->ws.dodge_rate[owner] = dodge_pct / 100.0f;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(7, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_7_round_start)});
SOUL_PROGRAM(725, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_725_arm,
                    false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_725_round_start)});
SOUL_PROGRAM(1502, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1502_round_start)});
