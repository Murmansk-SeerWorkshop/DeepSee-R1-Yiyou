 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 395;
constexpr int kWiredKeyBase = 990774000;    

 
void k272_read_row(BattleContext* ctx, int owner, int& pct, int& anomaly) {
    pct = 10;
    anomaly = static_cast<int>(AbnormalStatusId::Fear);
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 2) {
        pct = db[2];    
    }
    if (db.size() > 3 && db[3] > 0) {
        anomaly = db[3];
    }
}

 
EffectResult k272_395_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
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
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int pct = 10;
            int anomaly = static_cast<int>(AbnormalStatusId::Fear);
            k272_read_row(c, owner, pct, anomaly);
            if (pct <= 0) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(c, 1 - owner, anomaly,
                                                random_anomaly_duration(), owner, pct,
                                                ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k272_395_arm,
                         false,  true)});
