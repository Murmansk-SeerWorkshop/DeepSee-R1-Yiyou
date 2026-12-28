 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
 
 
 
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


constexpr int kMarkId = 326;

struct K209Runtime {
    bool watcher_armed = false;
    int ledger_round = -1;
    int ledger = 0;
};

K209Runtime& k209_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K209Runtime{};
    }
    return std::any_cast<K209Runtime&>(storage[kMarkId]);
}

EffectResult k209_326_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K209Runtime& rt = k209_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    const HostRow row = host_row(ctx, a, 326);
    const int chance = db_at(row, 0, 30);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;    
            }
            K209Runtime& rt = k209_runtime(wctx, owner);
            if (rt.ledger_round != wctx->roundCount) {
                rt.ledger_round = wctx->roundCount;
                rt.ledger = 0;
            }
            rt.ledger += ev.amount;
        },
        WatcherScope::TEAM);
     
     
    (void)chance;
    return EffectResult::kOk;
}

 
EffectResult k209_326_round_completion(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    K209Runtime& rt = k209_runtime(ctx, owner);
    if (rt.ledger_round != ctx->roundCount || rt.ledger <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int chance = db_at(row, 0, 30);
    const int taken = rt.ledger;
    rt.ledger_round = -1;
    rt.ledger = 0;
    if (!roll_soul_percent(*ctx, kMarkId, 0, owner, owner, chance)) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(owner);
    const int deficit = resolve_pet_max_hp(self) - self.hp;
    if (deficit > 0) {
        (void)g_core->heal_amount(ctx, owner, taken < deficit ? taken : deficit);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k209_326_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_COMPLETION,
                        &k209_326_round_completion,  false,  false,
                        SoulScope::STAGE,  true)});
