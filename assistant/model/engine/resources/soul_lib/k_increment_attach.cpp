 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 807;
constexpr int kCounterKey = 807;          
constexpr int kArmKeyBase = 990807000;    

struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, int owner) {
    HostRow row;
    if (!ctx || owner < 0 || owner > 1) {
        return row;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

int use_count(BattleContext* ctx, int owner) {
    return any_int_or(ctx->getPet(owner).on_stage_storage[kCounterKey], 0);
}

 
EffectResult k348_807_count(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kArmKeyBase + 100 + owner;    
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            ElfPet& pet = c->getPet(owner);
            const int n = any_int_or(pet.on_stage_storage[kCounterKey], 0);
            pet.on_stage_storage[kCounterKey] = n + 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k348_807_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kArmKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->deal_pink_damage || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const HostRow row = host_row(c, owner);
            const int step = db_at(row, 0, 100);
            const int cap = db_at(row, 1, 400);
             
             
            const int ordinal = use_count(c, owner);
            int amount = step * ordinal;
            if (cap > 0 && amount > cap) {
                amount = cap;
            }
            if (amount > 0) {
                (void)g_core->deal_pink_damage(c, c->opponent(owner), amount,
                                               DamageKind::FIXED, owner);
            }
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k348_807_count,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k348_807_arm,
                         false,  true, SoulScope::STAGE,
                         true)});
