 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>
#include <array>
#include <span>

namespace {

constexpr int kMarkId = 645;
constexpr int kCountFallback = 2;    
constexpr int kDeltaFallback = 1;    

 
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

 
EffectResult k282_645_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    constexpr int total = BattleContext::kAbilityLevelSlotCount;
    const int count = std::clamp(db_at(row, 0, kCountFallback), 0, total);
    const int delta = db_at(row, 1, kDeltaFallback);
    if (count == 0 || delta == 0) {
        return EffectResult::kOk;
    }
     
    std::array<ChanceOption, total> bag{};
    for (int i = 0; i < total; ++i) {
        bag[i] = {i, 1};
    }
    for (int pick = 0; pick < count; ++pick) {
        const auto remaining = std::span{bag}.subspan(pick);
        const int slot = choose_soul_slot(*ctx, kMarkId, 0, owner, owner, remaining);
        const auto selected = std::ranges::find(remaining, slot, &ChanceOption::id);
        std::iter_swap(remaining.begin(), selected);
        (void)g_core->stat_change(ctx, owner, slot, delta);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k282_645_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
