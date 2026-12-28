 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 259;

struct EpochGuard {
    int armed_epoch = -1;
};

bool already_armed_this_epoch(BattleContext* ctx, int owner) {
    ElfPet& pet = ctx->getPet(owner);
    if (!pet.soulmark_storage.count(kMarkId)) {
        pet.soulmark_storage[kMarkId] = EpochGuard{};
    }
    EpochGuard& guard = std::any_cast<EpochGuard&>(pet.soulmark_storage[kMarkId]);
    if (guard.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    guard.armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

EffectResult k197_259_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || already_armed_this_epoch(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            ElfPet& foe = c->getPet(c->opponent(owner));
            if (foe.hp <= 0) {
                return;
            }
            (void)g_core->deal_pink_damage(c, c->opponent(owner), foe.hp / 10,
                                           DamageKind::FIXED, owner);
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k197_259_arm,
                         false,  true)});
