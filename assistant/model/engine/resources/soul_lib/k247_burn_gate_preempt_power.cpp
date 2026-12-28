 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

namespace {

constexpr int kMark = 739;

bool has_burn(BattleContext* ctx, int side) {
    return g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, side,
                                      static_cast<int>(AbnormalStatusId::Burn));
}

 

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

 
 
 

EffectResult soulmark_739_fmr(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int preempt = db_at(row, 1, -1);
    if (preempt <= 0) {
        return EffectResult::kOk;    
    }
    if (!has_burn(ctx, 1 - owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += preempt;
    return EffectResult::kOk;
}

 

EffectResult soulmark_739_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5 || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (!has_burn(ctx, 1 - owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int mult = db_at(row, 0, 2);
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0 && mult > 1) {
        view = view.value * mult;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(739, {SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_739_fmr,
                     false,  false, SoulScope::STAGE,
                     true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT,
                    &soulmark_739_skill_effect,  false,  false),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT,
                    &soulmark_739_skill_effect,  false,  false)});
