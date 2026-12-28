 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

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


constexpr int kMarkId = 321;

struct K200Runtime {
    bool watcher_armed = false;
};

K200Runtime& k200_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K200Runtime{};
    }
    return std::any_cast<K200Runtime&>(storage[kMarkId]);
}

EffectResult k200_321_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K200Runtime& rt = k200_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
     
    const HostRow row = host_row(ctx, a, 321);
    const int pct = db_at(row, 0, 30);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->heal_amount) {
                return;
            }
            const int opp = wctx->opponent(owner);
            if (ev.target != opp || ev.actor != owner || ev.amount <= 0) {
                return;    
            }
            if (!wctx->crit_happened[owner]) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            (void)g_core->heal_amount(wctx, owner, ev.amount * pct / 100);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k200_321_arm,
                         false,  true)});
