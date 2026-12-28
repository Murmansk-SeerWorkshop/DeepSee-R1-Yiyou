 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 883;
constexpr int kWiredKeyBase = 991437000;    
constexpr int kPendingBase = 991438000;     

 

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

 

EffectResult soulmark_883_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const bool full = self.hp > 0 && self.hp == resolve_pet_max_hp(self);
    ctx->plugin_storage[kPendingBase + owner] = full ? 1 : 0;
    return EffectResult::kOk;
}

 

EffectResult soulmark_883_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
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
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            const auto pit = wctx->plugin_storage.find(kPendingBase + owner);
            if (pit == wctx->plugin_storage.end() || any_int_or(pit->second, 0) != 1) {
                return;    
            }
            wctx->plugin_storage.erase(pit);    
            bool landed = false;
            if (g_core && g_core->apply_anomaly_checked) {
                landed = anomaly_triggered(g_core->apply_anomaly_checked(
                    wctx, 1 - owner, static_cast<int>(AbnormalStatusId::Fear),
                    random_anomaly_duration(), owner, 100, ChanceSource::SoulMark));
            }
             
            if (!landed && g_core && g_core->break_round_effects) {
                (void)g_core->break_round_effects(wctx, 1 - owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_883_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const auto pit = ctx->plugin_storage.find(kPendingBase + owner);
    if (pit == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(pit);
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, 1 - owner);    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(883, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_883_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_883_round_start,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_883_round_end,
                     false,  false)});
