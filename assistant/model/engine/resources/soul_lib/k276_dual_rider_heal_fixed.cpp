 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 606;
constexpr int kWiredKeyBase = 990776000;    

 
void k276_read_row(BattleContext* ctx, int owner, int& heal, int& points) {
    heal = 120;
    points = 120;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1 && db[1] > 0) {
        heal = db[1];
    }
    if (db.size() > 3 && db[3] > 0) {
        points = db[3];
    }
}

 
EffectResult k276_606_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->heal_amount || !g_core->fixed_damage) {
                return;
            }
            if (ev.actor != owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int heal = 120;
            int points = 120;
            k276_read_row(c, owner, heal, points);
            if (heal <= 0 && points <= 0) {
                return;
            }
            if (!ev.used_attribute) {
                if (heal > 0) {
                    (void)g_core->heal_amount(c, owner, heal);
                }
            } else if (points > 0) {
                (void)g_core->fixed_damage(c, 1 - owner, points);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k276_606_arm,
                         false,  true)});
