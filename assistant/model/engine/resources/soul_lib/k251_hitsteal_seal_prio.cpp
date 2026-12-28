 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 882;
constexpr int kLedgerPrioBase = 990760700;    
constexpr int kLedgerSealBase = 990760800;    
constexpr int kLedgerSealDoneBase = 990760900;   
constexpr int kCombatStatCount = 6;

struct K251Runtime {
    bool watcher_armed = false;
};

K251Runtime& k251_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K251Runtime{};
    }
    return std::any_cast<K251Runtime&>(storage[kMarkId]);
}

struct K251Row {
    int seal_rounds = 2;
    int prio_rounds = 2;
    int prio_amount = 1;
};

K251Row k251_read_row(BattleContext* ctx, int owner) {
    K251Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.seal_rounds = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.prio_rounds = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        row.prio_amount = db[2];
    }
    return row;
}

bool side_has_any_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < kCombatStatCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 

EffectResult k251_882_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K251Runtime& rt = k251_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    const K251Row row = k251_read_row(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, row](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || ev.target != owner || ev.actor == owner
                || ev.amount <= 0 || ev.actor < 0 || ev.actor > 1) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            if (wctx->getPet(owner).hp <= 0) {
                return;
            }
            if (side_has_any_boost(wctx, ev.actor)) {
                if (g_core->transfer_stat_boosts(wctx, ev.actor, owner) > 0) {
                     
                    wctx->plugin_storage[kLedgerPrioBase + owner] =
                        wctx->roundCount + row.prio_rounds;
                }
            } else {
                 
                wctx->plugin_storage[kLedgerSealBase + owner] =
                    wctx->roundCount + row.seal_rounds;
                wctx->plugin_storage.erase(kLedgerSealDoneBase + owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult k251_882_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K251Row row = k251_read_row(ctx, owner);
    const auto prio = ctx->plugin_storage.find(kLedgerPrioBase + owner);
    if (prio != ctx->plugin_storage.end()
        && any_int_or(prio->second) >= ctx->roundCount) {
        ctx->ws.preemptive_level[owner] += row.prio_amount;
    }
    const auto seal = ctx->plugin_storage.find(kLedgerSealBase + owner);
    const auto seal_done = ctx->plugin_storage.find(kLedgerSealDoneBase + owner);
    if (seal != ctx->plugin_storage.end()
        && seal_done == ctx->plugin_storage.end()
        && any_int_or(seal->second) >= ctx->roundCount) {
        (void)g_core->seal_skill(ctx,  owner,  ctx->opponent(owner),
                                  kMarkId,  true,
                                  false,  0,
                                  row.seal_rounds,
                                  true,  -1,
                                 EffectScope::ON_STAGE,  false,
                                  100,  false);
        ctx->plugin_storage[kLedgerSealDoneBase + owner] = 1;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k251_882_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k251_882_move_right,
                         false,  false, SoulScope::STAGE,
                         true)});
