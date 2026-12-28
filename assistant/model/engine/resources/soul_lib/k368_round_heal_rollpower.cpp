 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>

namespace {

constexpr int kMarkId = 372;

 
struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult k368_372_round_heal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(a.owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int per_mille = db_at(row, 0, 166);
    if (per_mille <= 0) {
        return EffectResult::kOk;    
    }
    const int heal = resolve_pet_max_hp(self) * per_mille / 1000;    
    if (heal <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, a.owner, heal);
    return EffectResult::kOk;
}

 
EffectResult k368_372_roll_power(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5
        || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int per_mille = db_at(row, 1, 166);
    if (per_mille <= 0) {
        return EffectResult::kOk;    
    }
    if (!roll_soul_gate(*ctx, kMarkId, 0, owner, owner, per_mille, 1000, ChanceSingleton::SkipDraw)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 
void panel_372_pre_battle(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.soulMark.id != kMarkId) {
        return;
    }
    const std::vector<int>& db = pet.soulMark.args.owned_int_args;
    if (db.size() < 4) {
        return;    
    }
    const int atk_add = db[2];
    const int hp_add = db[3];
     
    if (atk_add > 0) {
        pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK] += atk_add;
        pet.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK] += atk_add;
    }
    if (hp_add > 0) {
        pet.numericalBase[NumericalPropertyIndex::HP] += hp_add;
        pet.numericalProperties[NumericalPropertyIndex::HP] += hp_add;
    }
}

}   

 
 
SOUL_PRE_BATTLE(kMarkId, PreBattlePhase::STAT_MODIFY, panel_372_pre_battle);
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k368_372_round_heal,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k368_372_roll_power),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k368_372_roll_power)});
