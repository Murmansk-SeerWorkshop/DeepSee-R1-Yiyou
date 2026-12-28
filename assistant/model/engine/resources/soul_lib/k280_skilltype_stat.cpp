 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 884;
constexpr int kDefenseSlot = 2;    
constexpr int kSpDefenseSlot = 3;  
constexpr int kDefDeltaFallback = 2;    
constexpr int kSpDefDeltaFallback = 2;  

 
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

 
EffectResult k280_884_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return EffectResult::kOk;
    }
    const bool is_attack = skills[static_cast<std::size_t>(slot)].type != SkillType::Attribute;
    const HostRow row = host_row(ctx, a, kMarkId);
    if (is_attack) {
        const int delta = db_at(row, 0, kDefDeltaFallback);
        if (delta != 0) {
            (void)g_core->stat_change(ctx, owner, kDefenseSlot, delta);
        }
    } else {
        const int delta = db_at(row, 1, kSpDefDeltaFallback);
        if (delta != 0) {
            (void)g_core->stat_change(ctx, owner, kSpDefenseSlot, delta);
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k280_884_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k280_884_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false)});
