 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <effects/rule_center.h>

namespace {

 
 
 
 
 
 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}


constexpr int kWiredBase = 990176000;    

 
bool own_skill_event(BattleContext* ctx, int owner, const BattleEvent& ev, int mark_id,
                     bool attr_branch) {
    if (ev.actor != owner || static_cast<bool>(ev.used_attribute) != attr_branch) {
        return false;
    }
    return onstage_has_soul_mark(ctx, owner, mark_id);
}

 
void wire_branch_watcher(BattleContext* ctx, int owner, int branch, bool attr_branch,
                         int chance, int anomaly_id) {
    const int opp = 1 - owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, opp, attr_branch, chance, anomaly_id](BattleContext* wctx,
                                                      const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (!own_skill_event(wctx, owner, ev, 718, attr_branch)) {
                return;
            }
            (void)g_core->apply_anomaly_checked(wctx, opp, anomaly_id,
                                                random_anomaly_duration(), owner,
                                                chance, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
}

 
EffectResult k176_718_arm(BattleContext* ctx, const SoulNodeArgs& a, int branch,
                          bool attr_branch, int fallback_chance, int fallback_anomaly) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const auto key = static_cast<unsigned long long>(kWiredBase + branch * 10 + owner);
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, 718);
    const int chance = db_at(row, attr_branch ? 3 : 0, fallback_chance);
    const int anomaly_id = db_at(row, attr_branch ? 4 : 1, fallback_anomaly);
    if (chance < 0 || anomaly_id < 0) {
        return EffectResult::kOk;    
    }
    wire_branch_watcher(ctx, owner, branch, attr_branch, chance, anomaly_id);
    return EffectResult::kOk;
}

EffectResult k176_718_attack_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    return k176_718_arm(ctx, a,  0,  false,
                         -1,  -1);
}

EffectResult k176_718_attr_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    return k176_718_arm(ctx, a,  1,  true,
                         -1,  -1);
}

}   

 
 
 
SOUL_PROGRAM(718, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k176_718_attack_arm,
                    false,  true, SoulScope::STAGE,
                    true),
                   SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k176_718_attr_arm,
                    false,  true, SoulScope::STAGE,
                    false)});
