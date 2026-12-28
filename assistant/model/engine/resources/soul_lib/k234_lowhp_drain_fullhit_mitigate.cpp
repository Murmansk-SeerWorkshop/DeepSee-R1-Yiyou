 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 836;
constexpr int kWiredKeyBase = 991433000;    
constexpr int kChargeBase = 991434000;      

 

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

int charge_of(BattleContext* ctx, int owner) {
    const auto it = ctx->plugin_storage.find(kChargeBase + owner);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 

EffectResult soulmark_836_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int low_denom = db_at(row, 0, -1);
    const int drain_denom = db_at(row, 1, -1);
    const int charges = db_at(row, 2, -1);
    const int reduce_pct = db_at(row, 3, -1);
    if (low_denom <= 0 || drain_denom <= 0 || charges <= 0 || reduce_pct <= 0) {
        return EffectResult::kOk;    
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);

     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, reduce_pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMark)) {
                return;
            }
            if (charge_of(c, bucket_owner) <= 0) {
                return;
            }
            d.reduce_general(reduce_pct);
            auto& ch = c->plugin_storage[kChargeBase + bucket_owner];
            ch = any_int_or(ch, 0) - 1;    
        });

     
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, charges](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMark)) {
                return;
            }
            const ElfPet& self = c->getPet(bucket_owner);
            if (self.hp <= 0 || self.hp != resolve_pet_max_hp(self)) {
                return;    
            }
            if (charge_of(c, bucket_owner) > 0) {
                return;    
            }
            c->plugin_storage[kChargeBase + bucket_owner] = charges;
        });

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, low_denom, drain_denom](BattleContext* wctx, const BattleEvent& ev) {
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
            const ElfPet& self = wctx->getPet(owner);
            const ElfPet& foe = wctx->getPet(1 - owner);
            const int max_hp = resolve_pet_max_hp(self);
            if (self.hp <= 0 || foe.hp <= 0 || max_hp <= 0) {
                return;
            }
            if (self.hp >= max_hp / low_denom) {
                return;    
            }
            const int drain = resolve_pet_max_hp(foe) / drain_denom;
            (void)absorb_hp::take(wctx, owner, 1 - owner, drain, DamageKind::PERCENT_VALUE);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(836, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_836_arm,
                     false,  true)});
