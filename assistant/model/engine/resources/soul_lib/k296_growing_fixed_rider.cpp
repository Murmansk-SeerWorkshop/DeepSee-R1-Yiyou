 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 629;
constexpr int kLedgerKeyBase = 990796000;    
constexpr int kWiredKeyBase = 990797000;     

 
void k296_read_row(BattleContext* ctx, int owner, int& step, int& cap) {
    step = 50;
    cap = 300;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        step = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        cap = db[1];
    }
}

 
EffectResult k296_629_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    int step = 50;
    int cap = 300;
    k296_read_row(ctx, a.owner, step, cap);
    const int key = kLedgerKeyBase + a.owner;
    const int cur = any_int_or(ctx->plugin_storage[key], 0);
    ctx->plugin_storage[key] = (cur + step > cap) ? cap : cur + step;
    return EffectResult::kOk;
}

 
EffectResult k296_629_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kLedgerKeyBase + owner] = 0;
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->fixed_damage) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int value = any_int_or(c->plugin_storage[kLedgerKeyBase + owner], 0);
            if (value <= 0) {
                return;
            }
            (void)g_core->fixed_damage(c, 1 - owner, value);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k296_629_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k296_629_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
