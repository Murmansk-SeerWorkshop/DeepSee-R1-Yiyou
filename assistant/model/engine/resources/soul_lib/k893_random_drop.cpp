 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990703000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_893_arm(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 893, owner)) {
        return EffectResult::kOk;
    }
    const int drop_count = [&] {
        if (!ctx) {
            return 0;
        }
        const int slot = ctx->find_pet_with_soulmark(owner, 893);
        if (slot < 0 || slot > 5) {
            return 0;
        }
        const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        return db.empty() ? 0 : db[0];
    }();
    const int drop_amount = [&] {
        if (!ctx) {
            return 0;
        }
        const int slot = ctx->find_pet_with_soulmark(owner, 893);
        if (slot < 0 || slot > 5) {
            return 0;
        }
        const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        return db.size() > 1 ? db[1] : 0;
    }();
    if (drop_count <= 0 || drop_amount <= 0 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, drop_count, drop_amount](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 893)) {
                return;
            }
            const int opp = 1 - owner;
            int picked[6] = {};
            int done = 0;
            int guard = 0;
            while (done < drop_count && guard < 100) {
                ++guard;
                const int slot = choose_soul_range(*wctx, 893, 0, owner, opp, 0, 5);
                if (picked[slot]) {
                    continue;
                }
                picked[slot] = 1;
                ++done;
                (void)g_core->stat_drop(wctx, opp, slot, drop_amount, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(893, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_893_arm,
                     false,  true)});
