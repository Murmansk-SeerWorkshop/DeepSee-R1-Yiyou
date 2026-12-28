 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 373;
constexpr int kReduceFallback = 150;    
constexpr int kSpeedSlot = kAbilityLevelIndexSpeed;    
constexpr int kLowHpFlagBase = 991473000;    

 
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

int flag_get(BattleContext* ctx, int owner) {
    const auto it = ctx->plugin_storage.find(kLowHpFlagBase + owner);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

 
EffectResult k261_373_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired_key = 990261000 + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);

    const HostRow row = host_row(ctx, a, kMarkId);
    const int amount = db_at(row, 1, kReduceFallback);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [owner, amount](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMarkId)) {
                return;
            }
            if (flag_get(c, bucket_owner) != 1) {
                return;    
            }
            d.final = std::max(0, d.final - amount);
        });
    return EffectResult::kOk;
}

 
EffectResult k261_373_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    const int opp = ctx->opponent(owner);
    const int self_hp = ctx->getPet(owner).hp;
    const int opp_hp = ctx->getPet(opp).hp;
    ctx->plugin_storage[kLowHpFlagBase + owner] = (self_hp < opp_hp) ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k261_373_after_action(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, owner, kSpeedSlot,  1);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k261_373_arm,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_START, &k261_373_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_END, &k261_373_after_action,
                         false,  false, SoulScope::STAGE,
                         false)});
