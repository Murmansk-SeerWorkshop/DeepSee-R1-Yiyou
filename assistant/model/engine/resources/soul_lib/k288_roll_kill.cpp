 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 627;
constexpr int kChanceFallback = 4;     
constexpr int kChanceAuditBase = 991288000;    
constexpr int kWiredKeyBase = 990288000;        

 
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

 
EffectResult k288_627_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired_key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);

     
    const HostRow row = host_row(ctx, a, kMarkId);
    const int chance = row.valid ? db_at(row, 0, kChanceFallback) : kChanceFallback;
    if (chance <= 0) {
        return EffectResult::kOk;
    }

    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, chance](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->force_hp_to_zero) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
            c->plugin_storage[kChanceAuditBase + owner] = chance;
            const int opp = c->opponent(owner);
            if (!roll_soul_percent(*c, kMarkId, 0, owner, opp, chance)) {
                return;
            }
            if (c->getPet(opp).hp <= 0) {
                return;    
            }
            (void)g_core->force_hp_to_zero(c, opp, owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k288_627_arm,
                         false,  true, SoulScope::STAGE,
                         false)});
