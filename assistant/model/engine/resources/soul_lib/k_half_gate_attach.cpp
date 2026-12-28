 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1421;
constexpr int kDenomFallback = 2;     
constexpr int kFlatFallback = 150;    
constexpr int kWiredKeyBase = 990358000;   

 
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

 
 
bool already_armed(BattleContext* ctx, int owner) {
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
EffectResult k358_1421_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || already_armed(ctx, owner)) {
        return EffectResult::kOk;
    }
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
            const int denom = db_at(row, 0, kDenomFallback);
            const int flat = db_at(row, 1, kFlatFallback);
            if (denom <= 0 || flat <= 0) {
                return;    
            }
            const ElfPet& self = c->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            if (max_hp <= 0 || self.hp <= 0) {
                return;
            }
            const long long scaled = static_cast<long long>(self.hp) * denom;
            int amount = 0;
            if (scaled > static_cast<long long>(max_hp)) {
                amount = flat;              
            } else if (scaled < static_cast<long long>(max_hp)) {
                amount = flat * 2;          
            } else {
                return;                     
            }
            (void)g_core->deal_pink_damage(c, c->opponent(owner), amount,
                                           DamageKind::FIXED, owner);
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k358_1421_arm,
                         false,  true, SoulScope::STAGE,
                         false)});
