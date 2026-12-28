 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k351GrindCountKey = 990178001;    

 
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

 
EffectResult soulmark_351_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 351);
    const int permille = db_at(row, 0, -1);
    const int denom = db_at(row, 1, 5);
    if (permille <= 0 || denom <= 0) {
        return EffectResult::kOk;    
    }
     
    if (row.monster_id == 2770 && ctx->is_boss_challenge) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, permille](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 351)) {
                return;
            }
            if (!roll_soul_percent(*c, 351, 0, owner, owner, permille / 10)) {    
                return;
            }
            ElfPet& host = c->seerRobot[owner].elfPets[c->on_stage[owner]];
            flag_set(host, k351GrindCountKey, flag_get(host, k351GrindCountKey) + 1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult soulmark_351_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 351)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    const int hits = flag_get(host, k351GrindCountKey);
    if (hits <= 0) {
        return EffectResult::kOk;
    }
    flag_set(host, k351GrindCountKey, 0);
    const HostRow row = host_row(ctx, args, 351);
    const int denom = db_at(row, 1, 5);
    ElfPet& foe = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (foe.hp <= 0) {
        return EffectResult::kOk;    
    }
    const int grind = resolve_pet_max_hp(foe) / denom;
    for (int i = 0; i < hits; ++i) {
        (void)g_core->deal_pink_damage(ctx, opp, grind, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(351, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_351_arm),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_351_round_end)});
