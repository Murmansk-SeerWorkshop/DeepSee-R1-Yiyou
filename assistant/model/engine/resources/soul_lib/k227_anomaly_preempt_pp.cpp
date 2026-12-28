 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 2011;
constexpr int kPreemptFlagBase = 990227000;    
constexpr int kDrainFlagBase = 990227100;      

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = 990227200 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
 
bool has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 

EffectResult soulmark_2011_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int drain_flag_key = kDrainFlagBase + owner;
    const auto stale = ctx->plugin_storage.find(drain_flag_key);
    if (stale != ctx->plugin_storage.end()
        && std::any_cast<int>(stale->second) < ctx->roundCount) {
        ctx->plugin_storage.erase(stale);    
    }
    if (!onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    if (has_any_anomaly(ctx, owner) || has_any_anomaly(ctx, 1 - owner)) {
        ctx->plugin_storage[kPreemptFlagBase + owner] = 1;
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_2011_fmr(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const int key = kPreemptFlagBase + owner;
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(it);
    const HostRow row = host_row(ctx, args, kMark);
    const int bonus = db_at(row, 0, 2);
    if (bonus > 0) {
        ctx->ws.preemptive_level[owner] += bonus;
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_2011_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int pp_down = db_at(row, 1, 1);
    const int pp_up = db_at(row, 2, 1);
    if (pp_down <= 0 && pp_up <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& opp = ctx->getPet(1 - owner);
    ElfPet& self = ctx->getPet(owner);
    for (Skills& s : opp.skills) {
        if (pp_down > 0 && s.pp > 0) {
            s.pp -= pp_down;
            if (s.pp < 0) {
                s.pp = 0;
            }
        }
    }
    for (Skills& s : self.skills) {
        if (pp_up > 0 && s.pp >= 0 && s.pp < s.maxPP) {
            s.pp = std::min(s.maxPP, s.pp + pp_up);
        }
    }
     
    bool all_zero = !opp.skills.empty();
    for (const Skills& s : opp.skills) {
        if (s.maxPP > 0 && s.pp > 0) {
            all_zero = false;
            break;
        }
    }
    if (all_zero) {
        ctx->plugin_storage[kDrainFlagBase + owner] = ctx->roundCount + 1;    
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_2011_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner
                || !onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            const int key = kDrainFlagBase + owner;
            const auto it = wctx->plugin_storage.find(key);
            if (it == wctx->plugin_storage.end()
                || std::any_cast<int>(it->second) != wctx->roundCount) {
                return;    
            }
            wctx->plugin_storage.erase(it);
            if (wctx->getPet(1 - owner).hp > 0 && g_core
                && g_core->force_hp_to_zero) {
                (void)g_core->force_hp_to_zero(wctx, 1 - owner, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(2011, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                                    &soulmark_2011_arm,
                                     false,  true, SoulScope::STAGE,
                                     true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START,
                                    &soulmark_2011_round_start,
                                     false,  false, SoulScope::STAGE,
                                     true),
                    SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT,
                                    &soulmark_2011_fmr,
                                     false,  false, SoulScope::STAGE,
                                     true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_END,
                                    &soulmark_2011_round_end,
                                     false,  false, SoulScope::STAGE,
                                     true)});
