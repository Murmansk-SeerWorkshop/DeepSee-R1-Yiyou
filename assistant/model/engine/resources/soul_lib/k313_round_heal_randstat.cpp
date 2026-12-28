 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>

namespace {

constexpr int kMarkId = 686;
constexpr int kHealFallback = 200;    
constexpr int kCountFallback = 3;     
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

 
std::array<int, BattleContext::kAbilityLevelSlotCount> random_distinct_slots(BattleContext& ctx, int owner, int n) {
    std::array<int, BattleContext::kAbilityLevelSlotCount> picked{};
    const int total = BattleContext::kAbilityLevelSlotCount;
    const int count = (n < 0) ? 0 : ((n > total) ? total : n);
    bool used[BattleContext::kAbilityLevelSlotCount] = {false};
    for (int i = 0; i < count; ++i) {
        int slot = 0;
         
        for (int attempt = 0; attempt < 64; ++attempt) {
            slot = choose_soul_range(ctx, kMarkId, 0, owner, owner, 0, total - 1);
            if (!used[slot]) {
                break;
            }
        }
        used[slot] = true;
        picked[i] = slot;
    }
    return picked;
}

 
EffectResult k313_686_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int heal = db_at(row, 0, kHealFallback);    
    const int count = db_at(row, 1, kCountFallback);   
    const int delta = db_at(row, 2, kDeltaFallback);   
     
    if (heal > 0) {
        (void)g_core->heal_amount(ctx, owner, heal);
    }
     
    if (count > 0 && delta != 0) {
        const std::array<int, BattleContext::kAbilityLevelSlotCount> slots =
            random_distinct_slots(*ctx, owner, count);
        for (int i = 0; i < count; ++i) {
            (void)g_core->stat_change(ctx, owner, slots[i], delta);
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k313_686_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
