 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990705000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

int row_db0(BattleContext* ctx, int owner, int mark_id) {
    const int slot = ctx->find_pet_with_soulmark(owner, mark_id);
    if (slot < 0 || slot > 5) {
        return 0;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    return db.empty() ? 0 : db[0];
}

 

EffectResult k186_1880_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1880)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    const int lost_pct = (max_hp - self.hp) * 100 / max_hp;
    if (!roll_soul_percent(*ctx, 1880, 0, owner, ctx->opponent(owner), lost_pct)) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, ctx->opponent(owner),
                                        static_cast<int>(AbnormalStatusId::Paralysis),
                                        random_anomaly_duration(), owner, lost_pct,
                                        ChanceSource::SoulMark);
    return EffectResult::kOk;
}

 

EffectResult k186_1880_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1880, owner)) {
        return EffectResult::kOk;
    }
    const int pursue_pct = row_db0(ctx, owner, 1880);
    if (pursue_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, pursue_pct](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1880)) {
                return;
            }
            const ElfPet& foe = c->getPet(c->opponent(owner));
            const int foe_max = resolve_pet_max_hp(foe);
            const int foe_lost = foe_max - foe.hp;
            if (foe_lost <= 0) {
                return;
            }
            const int pursue = foe_lost * pursue_pct / 100;
            if (pursue > 0) {
                g_core->deal_pink_damage(c, c->opponent(owner), pursue, DamageKind::FIXED,
                                         owner);
            }
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1880, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k186_1880_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k186_1880_round_end)});
