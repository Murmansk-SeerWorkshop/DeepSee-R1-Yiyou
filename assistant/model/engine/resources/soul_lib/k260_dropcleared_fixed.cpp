 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>

namespace {

constexpr int kMarkId = 332;
constexpr int kFixedFallback = 150;    

 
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

 
struct K260Runtime {
    int snapshot_round = -1;
    std::array<int, BattleContext::kAbilityLevelSlotCount> slots{};
    bool had_drop = false;    
};

K260Runtime& k260_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K260Runtime{};
    }
    return std::any_cast<K260Runtime&>(storage[kMarkId]);
}

 
EffectResult k260_332_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    K260Runtime& rt = k260_runtime(ctx, owner);
    rt.snapshot_round = ctx->roundCount;
    rt.had_drop = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[opp][i];
        rt.slots[i] = lv;
        if (lv < 0) {
            rt.had_drop = true;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k260_332_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K260Runtime& rt = k260_runtime(ctx, owner);
    if (rt.snapshot_round != ctx->roundCount || !rt.had_drop) {
        return EffectResult::kOk;    
    }
    const int opp = ctx->opponent(owner);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return EffectResult::kOk;    
        }
    }
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int fixed = db_at(row, 0, kFixedFallback);
    if (fixed <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, fixed, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k260_332_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_END, &k260_332_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
