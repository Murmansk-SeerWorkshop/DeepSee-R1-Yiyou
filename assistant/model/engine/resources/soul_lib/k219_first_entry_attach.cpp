 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kFirstKeyBase = 990726000;    

 

EffectResult k219_288_enter_record(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 288)) {
        return EffectResult::kOk;
    }
    const int key = kFirstKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[key] = ctx->roundCount;
    return EffectResult::kOk;
}

EffectResult k219_288_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, 288);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int window = db.size() > 0 ? db[0] : 3;
    const int attach = db.size() > 1 ? db[1] : 0;
    if (window <= 0 || attach <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, window, attach](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 288)) {
                return;
            }
            const auto it = c->plugin_storage.find(kFirstKeyBase + owner);
            if (it == c->plugin_storage.end()
                || c->roundCount - std::any_cast<int>(it->second) >= window) {
                return;    
            }
            (void)g_core->deal_pink_damage(c, c->opponent(owner), attach,
                                           DamageKind::FIXED, owner);
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(288, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k219_288_enter_record),
                   SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k219_288_arm)});
