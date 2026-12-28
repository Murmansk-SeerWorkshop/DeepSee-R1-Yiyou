 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1536;
constexpr int kWiredKeyBase = 991449000;      
constexpr int kUsedAttackBase = 991450000;    
constexpr int kHitBase = 991451000;           

 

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

 

EffectResult soulmark_1536_arm(BattleContext* ctx, const EffectArgs& args) {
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
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            wctx->plugin_storage[kUsedAttackBase + owner] = 1;
        },
        WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.amount <= 0) {
                return;
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            wctx->plugin_storage[kHitBase + owner] = 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_1536_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int attach_denom = db_at(row, 0, -1);
    const int attach_gate = db_at(row, 1, -1);
    const int heal_denom = db_at(row, 2, -1);
    const int heal_gate = db_at(row, 3, -1);
    if (attach_denom <= 0 || attach_gate <= 0 || heal_denom <= 0 || heal_gate <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0 || self.hp <= 0) {
        return EffectResult::kOk;
    }
    const bool low = self.hp < max_hp / attach_gate;    
    const auto uit = ctx->plugin_storage.find(kUsedAttackBase + owner);
    if (uit != ctx->plugin_storage.end()) {
        ctx->plugin_storage.erase(uit);
        const int attach = max_hp / attach_denom * (low ? 2 : 1);
        if (attach > 0 && g_core && g_core->deal_pink_damage) {
            (void)g_core->deal_pink_damage(ctx, 1 - owner, attach,
                                           DamageKind::FIXED, owner);
        }
    }
    const auto hit = ctx->plugin_storage.find(kHitBase + owner);
    if (hit != ctx->plugin_storage.end()) {
        ctx->plugin_storage.erase(hit);
        const int heal = max_hp / heal_denom * (low ? 2 : 1);
        if (g_core && g_core->heal_amount) {
            (void)g_core->heal_amount(ctx, owner, heal);
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1536, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1536_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1536_round_end,
                     false,  false)});
