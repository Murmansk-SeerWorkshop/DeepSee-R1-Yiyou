 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/shield_bank.h>

namespace {

 
constexpr int k809ShieldFlagKey = 990173001;   
constexpr int k809PreemptFlagKey = 990173002;  
constexpr int k809ShieldSource = 990173100;    

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
int flag_get(ElfPet& pet, int key) {
    auto it = pet.soulmark_storage.find(key);
    if (it == pet.soulmark_storage.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

void flag_set(ElfPet& pet, int key, int value) {
    pet.soulmark_storage[key] = int{value};
}

 
int flag_consume(ElfPet& pet, int key) {
    const int old = flag_get(pet, key);
    if (old != 0) {
        flag_set(pet, key, 0);
    }
    return old;
}

 
EffectResult soulmark_809_first_mover(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 809)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 809);
    if (db_at(row, 1, 1) <= 0) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx,  owner,  1 - owner,  809,
                        true,  true,  1,
                        0,  true,  -1,
                       EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
EffectResult soulmark_809_second_mover(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 809)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 809);
    if (db_at(row, 3, 1) <= 0) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    if (db_at(row, 0, 0) > 0) {
        flag_set(host, k809ShieldFlagKey, 1);
    }
    if (db_at(row, 2, 0) > 0) {
        flag_set(host, k809PreemptFlagKey, 1);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_809_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 809)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0 || !flag_consume(host, k809ShieldFlagKey)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 809);
    const int amount = db_at(row, 0, 0);
    if (amount > 0) {
        host.shield_bank_.add(ShieldBank::kSoulShieldPriority, amount, k809ShieldSource,
                               0);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_809_fmr_preempt(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 809)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0 || !flag_consume(host, k809PreemptFlagKey)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 809);
    const int bonus = db_at(row, 2, 0);
    if (bonus > 0) {
        ctx->ws.preemptive_level[owner] += bonus;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(809, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT,
                                   &soulmark_809_first_mover,
                                    false,  false, SoulScope::STAGE,
                                    true),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT,
                                   &soulmark_809_second_mover,
                                    false,  false, SoulScope::STAGE,
                                    true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_809_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT,
                                   &soulmark_809_fmr_preempt,
                                    false,  false, SoulScope::STAGE,
                                    true)});
