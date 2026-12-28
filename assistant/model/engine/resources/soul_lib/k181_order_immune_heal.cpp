 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k617ImmunitySource = 990181100;    

 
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

 
EffectResult soulmark_617_first_mover(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 617)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 617);
    const int rounds = db_at(row, 0, 2);
    if (rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         0,    
                         false,
                        EffectScope::ON_STAGE,  0,
                         617, ImmunityTier::Modern);
    return EffectResult::kOk;
}

 
EffectResult soulmark_617_second_mover(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 617)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 617);
    const int denom = db_at(row, 1, 3);
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, resolve_pet_max_hp(host) / denom);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(617, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT,
                                   &soulmark_617_first_mover),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT,
                                   &soulmark_617_second_mover)});
