 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 264;

struct K223Runtime {
    int entry_round = -1;
};

K223Runtime& k223_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K223Runtime{};
    }
    return std::any_cast<K223Runtime&>(storage[kMarkId]);
}

struct EpochGuard {
    int armed_epoch = -1;
};

bool already_armed_this_epoch(BattleContext* ctx, int owner) {
    ElfPet& pet = ctx->getPet(owner);
    if (!pet.soulmark_storage.count(kMarkId + 1)) {
        pet.soulmark_storage[kMarkId + 1] = EpochGuard{};
    }
    EpochGuard& guard = std::any_cast<EpochGuard&>(pet.soulmark_storage[kMarkId + 1]);
    if (guard.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    guard.armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

EffectResult k223_264_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || already_armed_this_epoch(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K223Runtime& rt = k223_runtime(ctx, owner);
    rt.entry_round = ctx->roundCount;
     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !onstage_has_soul_mark(c, bucket_owner, kMarkId)) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (k223_runtime(c, bucket_owner).entry_round != c->roundCount) {
                return;    
            }
            d.reduce_extra(50);
        });
     
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const K223Runtime& rt = k223_runtime(c, owner);
            if (rt.entry_round < 0 || c->roundCount - rt.entry_round >= 2) {
                return;    
            }
            (void)g_core->deal_pink_damage(c, c->opponent(owner), 100,
                                           DamageKind::FIXED, owner);
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k223_264_arm,
                         false,  true)});
