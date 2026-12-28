 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 345;
constexpr int kSpeedSlot = kAbilityLevelIndexSpeed;    
constexpr int kRollAuditBase = 991459000;               

 
EffectResult k259_345_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const int wired_key = 990259000 + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired_key, 1);

    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->stat_change) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
            int slot = c->on_stage[owner];
            if (slot < 0 || slot > 5) {
                slot = c->find_pet_with_soulmark(owner, kMarkId);
            }
            if (slot < 0 || slot > 5) {
                return;
            }
            const auto& db = c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            const int chance = (db.size() > 0) ? db[0] : 10;
            if (chance <= 0) {
                 
                 
                c->plugin_storage[kRollAuditBase + owner] = 0;
                return;
            }
            const bool hit = roll_soul_percent(*c, kMarkId, 0, owner, owner, chance);
             
            c->plugin_storage[kRollAuditBase + owner] = hit ? 1 : 0;
            if (!hit) {
                return;
            }
            (void)g_core->stat_change(c, owner, kSpeedSlot,  1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k259_345_arm,
                         false,  true, SoulScope::STAGE,
                         false)});
