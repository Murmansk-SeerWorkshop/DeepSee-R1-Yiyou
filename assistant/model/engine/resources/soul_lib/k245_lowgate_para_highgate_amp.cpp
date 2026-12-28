 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 798;
constexpr int kLowGateBase = 991445000;       
constexpr int kHighGateBase = 991446000;      
constexpr int kAmpRoundBase = 991447000;      

 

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

 

EffectResult soulmark_798_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int low_denom = db_at(row, 0, -1);
    const int high_denom = db_at(row, 1, -1);
    if (low_denom <= 0 || high_denom <= 0) {
        return EffectResult::kOk;    
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0 || self.hp <= 0) {
        ctx->plugin_storage[kLowGateBase + owner] = 0;
        ctx->plugin_storage[kHighGateBase + owner] = 0;
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kLowGateBase + owner] = self.hp < max_hp / low_denom ? 1 : 0;
    ctx->plugin_storage[kHighGateBase + owner] = self.hp > max_hp / high_denom ? 1 : 0;
    return EffectResult::kOk;
}

 

EffectResult soulmark_798_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int amp_pct = db_at(row, 2, -1);
    if (amp_pct < 0) {
        return EffectResult::kOk;
    }
    const auto lit = ctx->plugin_storage.find(kLowGateBase + owner);
    if (lit != ctx->plugin_storage.end() && any_int_or(lit->second, 0) == 1) {
        ctx->plugin_storage.erase(lit);
        if (g_core && g_core->apply_anomaly) {
            (void)g_core->apply_anomaly(ctx, 1 - owner,
                                        static_cast<int>(AbnormalStatusId::Paralysis),
                                         2, owner);
        }
    }
    const auto hit = ctx->plugin_storage.find(kHighGateBase + owner);
    if (hit != ctx->plugin_storage.end() && any_int_or(hit->second, 0) == 1) {
        ctx->plugin_storage[kAmpRoundBase + owner] = ctx->roundCount + 1;
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_798_fmr(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kAmpRoundBase + owner);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, -1) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(it);
    const HostRow row = host_row(ctx, args, kMark);
    const int amp_pct = db_at(row, 2, 50);
    ctx->ws.damage_add_pct[owner] += amp_pct;    
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(798, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_798_round_start,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_798_round_end,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_798_fmr,
                     false,  false, SoulScope::STAGE,
                     true)});
