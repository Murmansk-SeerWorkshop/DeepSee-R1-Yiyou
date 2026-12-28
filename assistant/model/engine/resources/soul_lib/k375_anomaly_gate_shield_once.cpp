 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/shield_bank.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 385;
constexpr int kShieldSource = 385;    
constexpr int kStatSlotCount = 6;

 
struct K375Runtime {
    bool shield_granted = false;
};

K375Runtime& k375_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K375Runtime{};
    }
    return std::any_cast<K375Runtime&>(storage[kMarkId]);
}

 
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

 
EffectResult k375_385_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);

    if (!ctx->has_any_active_abnormal_status(owner)) {
         
        const int drop_count = db_at(row, 1, 0);
        const int drop_amount = db_at(row, 2, 1);
        if (drop_count > 0 && drop_amount != 0 && g_core && g_core->stat_drop &&
            ctx->getPet(opp).hp > 0) {
            int picked[kStatSlotCount] = {};
            int done = 0;
            int guard = 0;
            while (done < drop_count && guard < 100) {
                ++guard;
                const int slot = choose_soul_range(*ctx, kMarkId, 0, owner, opp, 0, kStatSlotCount - 1);
                if (picked[slot]) {
                    continue;
                }
                picked[slot] = 1;
                ++done;
                (void)g_core->stat_drop(ctx, opp, slot, drop_amount, owner);
            }
        }
        return EffectResult::kOk;
    }

     
    K375Runtime& rt = k375_runtime(ctx, owner);
    const int shield_qty = db_at(row, 4, 0);
    if (!rt.shield_granted && shield_qty > 0) {
        ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority, shield_qty,
                                            kShieldSource,  0);
        rt.shield_granted = true;
    }
    return EffectResult::kOk;
}

 
void k375_385_panel(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.soulMark.id != kMarkId) {
        return;
    }
    const auto& db = pet.soulMark.args.owned_int_args;
    if (db.size() < 7) {
        return;    
    }
    if (db[5] > 0) {
        pet.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK] += db[5];
    }
    if (db[6] > 0) {
        pet.numericalProperties[NumericalPropertyIndex::HP] += db[6];
    }
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k375_385_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
SOUL_PRE_BATTLE(kMarkId, PreBattlePhase::STAT_MODIFY, k375_385_panel);
