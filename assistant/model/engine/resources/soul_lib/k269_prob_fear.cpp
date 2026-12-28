 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 186;
constexpr int kWiredKeyBase = 990769000;    

 
int k269_fear_pct(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return 0;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (!db.empty()) {
        return db[0];
    }
    return 10;
}

 
EffectResult k269_186_arm(BattleContext* ctx, const SoulNodeArgs& a) {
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
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int pct = k269_fear_pct(c, owner);
            if (pct <= 0) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(c, 1 - owner,
                                                static_cast<int>(AbnormalStatusId::Fear),
                                                random_anomaly_duration(), owner, pct,
                                                ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k269_186_arm,
                         false,  true)});
