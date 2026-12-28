 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 663;
constexpr int kDenomFallback = 2;     
constexpr int kFlatFallback = 250;    
constexpr int kHealPctFallback = 50;  
constexpr int kWiredKeyBase = 990347000;   

 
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

 
EffectResult k347_663_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || already_armed(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || bucket_owner != owner) {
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
            const int pct = db_at(row, 2, kHealPctFallback);
            if (denom <= 0) {
                return;    
            }
            const int opp = c->opponent(owner);
            const int opp_hp = c->getPet(opp).hp;
            if (opp_hp <= 0) {
                return;
            }
            const long long scaled = static_cast<long long>(d.final) * denom;
            if (scaled < static_cast<long long>(opp_hp)) {
                 
                if (flat > 0 && g_core->deal_pink_damage) {
                    (void)g_core->deal_pink_damage(c, opp, flat, DamageKind::FIXED, owner);
                }
            } else if (scaled > static_cast<long long>(opp_hp)) {
                 
                if (pct > 0 && g_core->heal_amount) {
                    (void)g_core->heal_amount(
                        c, owner,
                        static_cast<int>(static_cast<long long>(d.final) * pct / 100));
                }
            }
             
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k347_663_arm,
                         false,  true, SoulScope::STAGE,
                         false)});
