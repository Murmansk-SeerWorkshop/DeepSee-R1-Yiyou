 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 667;
constexpr int kStepFallback = 5;     
constexpr int kCapFallback = 30;     
constexpr int kWiredKeyBase = 991333000;    

 
struct K333Runtime {
    int stacks = 0;
};

K333Runtime& k333_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K333Runtime{};
    }
    return std::any_cast<K333Runtime&>(storage[kMarkId]);
}

 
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

 
EffectResult k333_667_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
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

    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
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
            K333Runtime& rt = k333_runtime(c, owner);
            ++rt.stacks;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k333_667_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int step = db_at(row, 0, kStepFallback);
    const int cap = db_at(row, 1, kCapFallback);
    if (step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    const K333Runtime& rt = k333_runtime(ctx, owner);
    if (rt.stacks <= 0) {
        return EffectResult::kOk;
    }
    int pct = rt.stacks * step;
    if (pct > cap) {
        pct = cap;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value <= 0) {
        return EffectResult::kOk;    
    }
    view = view.value * (100 + pct) / 100;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k333_667_arm,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k333_667_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k333_667_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false)});
