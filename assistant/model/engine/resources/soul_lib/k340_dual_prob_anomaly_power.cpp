 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 709;
constexpr int kBurnChanceSite = 0;
constexpr int kParalysisChanceSite = 1;
constexpr int kWiredKeyBase = 990840000;    

 
void k340_read_row(BattleContext* ctx, int owner, int& burn_pct, int& burn_code,
                   int& para_pct, int& para_code, int& mult) {
    burn_pct = 50;
    burn_code = static_cast<int>(AbnormalStatusId::Burn);
    para_pct = 30;
    para_code = static_cast<int>(AbnormalStatusId::Paralysis);
    mult = 2;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1) {
        burn_pct = db[1];    
    }
    if (db.size() > 2 && db[2] > 0) {
        burn_code = db[2];
    }
    if (db.size() > 3) {
        para_pct = db[3];    
    }
    if (db.size() > 4 && db[4] >= 0) {
        para_code = db[4];
    }
    if (db.size() > 6 && db[6] > 0) {
        mult = db[6];
    }
}

 
EffectResult k340_709_arm(BattleContext* ctx, const SoulNodeArgs& a) {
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
            int burn_pct = 50;
            int burn_code = static_cast<int>(AbnormalStatusId::Burn);
            int para_pct = 30;
            int para_code = static_cast<int>(AbnormalStatusId::Paralysis);
            int mult = 2;
            k340_read_row(c, owner, burn_pct, burn_code, para_pct, para_code, mult);
            const int opp = 1 - owner;
            if (c->getPet(opp).hp <= 0) {
                return;    
            }
            if (burn_pct > 0 && roll_soul_percent(*c, kMarkId, kBurnChanceSite, owner, opp, burn_pct) &&
                is_valid_abnormal_status_id(burn_code)) {
                (void)g_core->apply_anomaly_checked(c, opp, burn_code,
                                                    random_anomaly_duration(), owner,
                                                     100,
                                                    ChanceSource::SoulMark);
            }
            if (para_pct > 0 && roll_soul_percent(*c, kMarkId, kParalysisChanceSite, owner, opp, para_pct) &&
                is_valid_abnormal_status_id(para_code)) {
                (void)g_core->apply_anomaly_checked(c, opp, para_code,
                                                    random_anomaly_duration(), owner,
                                                     100,
                                                    ChanceSource::SoulMark);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k340_709_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
    if (!ctx->has_any_active_abnormal_status(opp)) {
        return EffectResult::kOk;    
    }
    int burn_pct = 50;
    int burn_code = static_cast<int>(AbnormalStatusId::Burn);
    int para_pct = 30;
    int para_code = static_cast<int>(AbnormalStatusId::Paralysis);
    int mult = 2;
    k340_read_row(ctx, owner, burn_pct, burn_code, para_pct, para_code, mult);
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * mult;    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k340_709_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k340_709_skill_effect),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k340_709_skill_effect)});
