 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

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


constexpr int kMarkId = 870;

struct K190Runtime {
    bool watcher_armed = false;    
};

K190Runtime& k190_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K190Runtime{};
    }
    return std::any_cast<K190Runtime&>(storage[kMarkId]);
}

EffectResult k190_870_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = ctx->opponent(owner);
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(opp);

     
    if (self.hp > 0 && foe.hp > 0 && self.hp < foe.hp) {
        const HostRow row = host_row(ctx, a, 870);
        const int rounds = db_at(row, 0, 2);
        if (rounds > 0) {
            ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                 0,  rounds,
                                 kMarkId,  false,
                                EffectScope::ON_STAGE,  0,
                                 kMarkId, ImmunityTier::Modern);
            ctx->rule_center_.grant_reflect(owner,  -1,
                                             kMarkId,
                                             owner,  rounds);
        }
    }

     
    K190Runtime& rt = k190_runtime(ctx, owner);
    if (!rt.watcher_armed) {
        rt.watcher_armed = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->stat_change) {
                    return;
                }
                if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                    return;    
                }
                if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                    return;
                }
                ElfPet& s = wctx->getPet(owner);
                ElfPet& f = wctx->getPet(wctx->opponent(owner));
                const int delta = (s.hp > 0 && f.hp > 0 && s.hp < f.hp) ? 2 : 1;
                (void)g_core->stat_change(wctx, owner,  2, delta);    
                (void)g_core->stat_change(wctx, owner,  3, delta);    
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k190_870_enter)});
