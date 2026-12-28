 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 309;
constexpr int kPendingKeyBase = 990808000;    
constexpr int kWiredKeyBase = 990809000;      

 
int k308_read_code(BattleContext* ctx, int owner) {
    int code = static_cast<int>(AbnormalStatusId::Poison);
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            code = db[0];
        }
    }
    return code;
}

 
EffectResult k308_309_after_defeated(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (find_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;    
    }
    const int code = k308_read_code(ctx, owner);
    if (!g_core->has_active_anomaly(ctx, 1 - owner, code)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[kPendingKeyBase + owner] = 1;
    return EffectResult::kOk;
}

 
EffectResult k308_309_arm(BattleContext* ctx, const SoulNodeArgs& a) {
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
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != 1 - owner) {
                return;    
            }
            if (c->plugin_storage.count(kPendingKeyBase + owner) == 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                c->plugin_storage.erase(kPendingKeyBase + owner);
                return;    
            }
            const int code = k308_read_code(c, owner);
            if (code > 0 && is_valid_abnormal_status_id(code)) {
                (void)g_core->apply_anomaly_checked(c, 1 - owner, code,
                                                    random_anomaly_duration(), owner,
                                                     100,
                                                    ChanceSource::SoulMark);
            }
            c->plugin_storage.erase(kPendingKeyBase + owner);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k308_309_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_AFTER_DEFEATED, &k308_309_after_defeated,
                         false,  false, SoulScope::STAGE,
                         false)});
