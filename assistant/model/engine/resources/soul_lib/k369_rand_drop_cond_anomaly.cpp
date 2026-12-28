 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1224;
constexpr int kStatSlotCount = 6;    

 
struct K369Runtime {
    int comp_round = -1;    
};

K369Runtime& k369_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K369Runtime{};
    }
    return std::any_cast<K369Runtime&>(storage[kMarkId]);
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

 
bool foe_has_stat_drop(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    for (int i = 0; i < kStatSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
void write_reduce_slot(BattleContext* ctx, int owner, int reduce_pct) {
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = reduce_pct;
            return;
        }
    }
}

 
EffectResult k369_1224_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(owner).hp <= 0 || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);

     
    const K369Runtime& rt = k369_runtime(ctx, owner);
    if (rt.comp_round >= 0 && rt.comp_round == ctx->roundCount - 1) {
        const int reduce = db_at(row, 4, 0);
        if (reduce > 0) {
            write_reduce_slot(ctx, owner, reduce);
        }
    }

     
    const int drop_count = db_at(row, 0, 0);
    const int drop_amount = db_at(row, 1, 1);
    if (drop_count > 0 && drop_amount != 0 && g_core && g_core->stat_drop) {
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

 
EffectResult k369_1224_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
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
    if (foe_has_stat_drop(ctx, opp)) {
         
         
        const int pct = db_at(row, 2, 0);
        const int anomaly = db_at(row, 3, 0);
        if (pct > 0 && anomaly > 0 && g_core && g_core->apply_anomaly_checked) {
            (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                                owner, pct, ChanceSource::SoulMark);
        }
    } else {
         
        k369_runtime(ctx, owner).comp_round = ctx->roundCount;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k369_1224_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k369_1224_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
