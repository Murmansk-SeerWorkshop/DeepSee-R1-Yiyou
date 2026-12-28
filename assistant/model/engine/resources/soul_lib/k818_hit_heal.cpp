 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990702000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_818_arm(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 818, owner)) {
        return EffectResult::kOk;
    }
    const int heal = [&] {
        if (!ctx) {
            return 0;
        }
        const int slot = ctx->find_pet_with_soulmark(owner, 818);
        if (slot < 0 || slot > 5) {
            return 0;
        }
        const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        return db.empty() ? 0 : db[0];
    }();
    if (heal <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, heal](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner || !g_core || !g_core->heal_amount) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 818)) {
                return;    
            }
            (void)g_core->heal_amount(c, owner, heal);
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(818, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_818_arm,
                     false,  true)});
