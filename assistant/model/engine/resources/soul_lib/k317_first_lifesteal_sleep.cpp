 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 339;
constexpr int kWiredKeyBase = 990817000;    

 
 
void k317_read_row(BattleContext* ctx, int owner, int& lifesteal, int& sleep_pct,
                   int& sleep_code) {
    lifesteal = 20;
    sleep_pct = 15;
    sleep_code = static_cast<int>(AbnormalStatusId::Sleep);
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1 && db[1] > 0) {
        lifesteal = db[1];
    }
    if (db.size() > 2) {
        sleep_pct = db[2];
    }
    if (db.size() > 3 && db[3] > 0) {
        sleep_code = db[3];
    }
}

 
EffectResult k317_339_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->apply_anomaly_checked) {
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
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->heal_amount ||
                !g_core->apply_anomaly_checked) {
                return;
            }
            if (!(ev.target == 1 - owner && ev.actor == owner)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
            const bool i_am_first =
                (owner == 0 && c->preemptive_right == PreemptiveRight::SEER_ROBOT_1) ||
                (owner == 1 && c->preemptive_right == PreemptiveRight::SEER_ROBOT_2);
            if (!i_am_first) {
                return;
            }
            int lifesteal = 20;
            int sleep_pct = 15;
            int sleep_code = static_cast<int>(AbnormalStatusId::Sleep);
            k317_read_row(c, owner, lifesteal, sleep_pct, sleep_code);
            const int amount = ev.amount > 0 ? ev.amount : 0;
            if (lifesteal > 0 && amount > 0) {
                (void)g_core->heal_amount(c, owner, amount * lifesteal / 100);
            }
            if (sleep_pct > 0 && roll_soul_percent(*c, kMarkId, 0, owner, ev.target, sleep_pct) &&
                is_valid_abnormal_status_id(sleep_code)) {
                (void)g_core->apply_anomaly_checked(c, 1 - owner, sleep_code,
                                                    random_anomaly_duration(), owner,
                                                     100,
                                                    ChanceSource::SoulMark);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k317_339_arm,
                         false,  true)});
