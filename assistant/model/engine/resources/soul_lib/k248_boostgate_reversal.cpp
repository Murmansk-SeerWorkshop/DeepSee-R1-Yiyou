 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 812;
constexpr int kGateBase = 990760600;    
constexpr int kCombatStatCount = 6;

bool side_has_any_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < kCombatStatCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

int k248_read_mode(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return 0;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    return db.size() > 0 ? db[0] : 0;    
}

 

EffectResult k248_812_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (side_has_any_boost(ctx, ctx->opponent(owner))) {
        ctx->plugin_storage[kGateBase + owner] = ctx->roundCount;
    }
    return EffectResult::kOk;
}

 

EffectResult k248_812_arm(BattleContext* ctx, const SoulNodeArgs& na) {
    if (!ctx || na.owner < 0 || na.owner > 1 || !g_core
        || !g_core->stat_boost_reversal || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = na.owner;
    const int mode = k248_read_mode(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, mode](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            const auto gate = wctx->plugin_storage.find(kGateBase + owner);
            if (gate == wctx->plugin_storage.end()
                || any_int_or(gate->second) != wctx->roundCount) {
                return;    
            }
            if (mode != 0) {
                (void)g_core->stat_boost_reversal(wctx, wctx->opponent(owner));
            } else {
                (void)g_core->clear_stat_boosts(wctx, wctx->opponent(owner));
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k248_812_round_start,
                         false,  false, SoulScope::STAGE),
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k248_812_arm,
                         false,  true, SoulScope::STAGE)});
