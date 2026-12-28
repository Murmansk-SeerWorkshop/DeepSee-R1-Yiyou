 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 616;
constexpr int kWiredKeyBase = 990803000;    

 
void k303_read_row(BattleContext* ctx, int owner, int& burn_code, int& atk_boost) {
    burn_code = static_cast<int>(AbnormalStatusId::Burn);
    atk_boost = 2;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1 && db[1] > 0) {
        burn_code = db[1];
    }
    if (db.size() > 3 && db[3] > 0) {
        atk_boost = db[3];
    }
}

 
EffectResult k303_616_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->stat_change) {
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
            if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->stat_change ||
                !g_core->has_active_anomaly) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int burn_code = static_cast<int>(AbnormalStatusId::Burn);
            int atk_boost = 2;
            k303_read_row(c, owner, burn_code, atk_boost);
            const int opp = 1 - owner;
            bool burned = false;
            if (burn_code > 0 && is_valid_abnormal_status_id(burn_code)) {
                (void)g_core->apply_anomaly_checked(c, opp, burn_code,
                                                    random_anomaly_duration(), owner,
                                                     100,
                                                    ChanceSource::SoulMark);
                burned = g_core->has_active_anomaly(c, opp, burn_code);
            }
            if (!burned && atk_boost > 0) {
                (void)g_core->stat_change(c, owner,  0, atk_boost);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k303_616_arm,
                         false,  true)});
