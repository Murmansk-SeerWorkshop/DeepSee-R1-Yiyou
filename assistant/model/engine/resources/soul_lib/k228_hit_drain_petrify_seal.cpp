 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1456;
constexpr int kLedgerPrioBase = 990760000;    
constexpr int kLedgerSealBase = 990760100;    
constexpr int kLedgerSealDoneBase = 990760200;   

 
constexpr int kCombatStatCount = 6;

struct K228Runtime {
    bool watcher_armed = false;
};

K228Runtime& k228_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K228Runtime{};
    }
    return std::any_cast<K228Runtime&>(storage[kMarkId]);
}

 
 
struct K228Row {
    int heal_denom = 3;
    int seal_rounds = 2;
    int prio_amount = 1;
    int petrify_pct = 50;
    int prio_rounds = 2;
};

K228Row k228_read_row(BattleContext* ctx, int owner) {
    K228Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.heal_denom = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.seal_rounds = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        row.prio_amount = db[2];
    }
    if (db.size() > 3 && db[3] > 0) {
        row.petrify_pct = db[3];
    }
    if (db.size() > 4 && db[4] > 0) {
        row.prio_rounds = db[4];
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

 

EffectResult k228_1456_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K228Runtime& rt = k228_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
     
    const K228Row row = k228_read_row(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, row](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->transfer_stat_boosts
                || !g_core->apply_anomaly_checked || !g_core->heal_amount
                || !g_core->deal_pink_damage) {
                return;
            }
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;    
            }
            if (ev.actor < 0 || ev.actor > 1) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            if (self.hp <= 0) {
                return;    
            }
            if (side_has_any_boost(wctx, ev.actor)) {
                 
                if (g_core->transfer_stat_boosts(wctx, ev.actor, owner) <= 0) {
                    return;    
                }
                 
                const int max_hp = resolve_pet_max_hp(self);
                const int amount = row.heal_denom > 0 ? max_hp / row.heal_denom : 0;
                if (amount > 0) {
                    const int hp_before = self.hp;
                    (void)g_core->heal_amount(wctx, owner, amount);
                    const int healed = self.hp - hp_before;
                    if (healed > 0) {
                        (void)g_core->deal_pink_damage(wctx, ev.actor, healed,
                                                       DamageKind::FIXED, owner);
                    }
                }
                 
                wctx->plugin_storage[kLedgerPrioBase + owner] =
                    wctx->roundCount + row.prio_rounds;
            } else {
                 
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    wctx, ev.actor, static_cast<int>(AbnormalStatusId::Petrify),
                    random_anomaly_duration(), owner, row.petrify_pct,
                    ChanceSource::SoulMark);
                if (!anomaly_triggered(r)) {
                    wctx->plugin_storage[kLedgerSealBase + owner] =
                        wctx->roundCount + row.seal_rounds;
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult k228_1456_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;    
    }
     
    const auto prio = ctx->plugin_storage.find(kLedgerPrioBase + owner);
    if (prio != ctx->plugin_storage.end()
        && any_int_or(prio->second) >= ctx->roundCount) {
        const K228Row row = k228_read_row(ctx, owner);
        if (row.prio_amount > 0) {
            ctx->ws.preemptive_level[owner] += row.prio_amount;
        }
    }
     
     
     
     
     
     
     
     
     
     
     
     
    const K228Row row = k228_read_row(ctx, owner);
    const auto seal = ctx->plugin_storage.find(kLedgerSealBase + owner);
    const auto seal_done = ctx->plugin_storage.find(kLedgerSealDoneBase + owner);
    if (seal != ctx->plugin_storage.end() && seal_done == ctx->plugin_storage.end()
        && any_int_or(seal->second) >= ctx->roundCount) {
        (void)g_core->seal_skill(ctx,  owner,  ctx->opponent(owner),
                                  kMarkId,  true,
                                  false,  0,
                                  row.seal_rounds,
                                  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
        ctx->plugin_storage[kLedgerSealDoneBase + owner] = 1;
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k228_1456_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k228_1456_move_right,
                         false,  false, SoulScope::STAGE,
                         true)});
