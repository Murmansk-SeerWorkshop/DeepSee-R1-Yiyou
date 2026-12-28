 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../gaia_runtime.h"
#include <effects/burn_perception.h>
#include "../burn_trio_runtime.h"

namespace {

 
bool chose_skill_this_round(const BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->roundChoice[side][0] == 1;
}

bool xitao_on_stage(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kXitaoPetId;
}

 
void grant_heal_block_ticket(BattleContext* ctx, int owner) {
    if (!ctx || !g_core) {
        return;
    }
    const int opp = 1 - owner;
    const int key = kXitaoHealBlockTicketBase + owner;
    int sid = 0;
    if (auto it = ctx->plugin_storage.find(key); it != ctx->plugin_storage.end()) {
        sid = any_int_or(it->second);
    }
     
    sid = ctx->rule_center_.grant_immune(
        opp, static_cast<int>(ImmunityType::HEAL_BLOCK), coverage_all(),  0,
         0, ctx->roundCount, sid,  false,
        EffectScope::TEAM,  -1,  0,  kXitaoMarkId,
        static_cast<int>(ImmunityTier::Modern),
         
         
        [opp, owner](const BattleContext* c, int) {
            return (c->seerRobot[owner].elfPets[c->on_stage[owner]].hp > 0
                    || c->plugin_storage.count(kGaiaPubReflectBase + owner))
                && is_burn_effective(c, opp);
        });
    ctx->plugin_storage[key] = sid;
}

 
void ensure_zhanyi_wiring(BattleContext* ctx) {
    if (!ctx || ctx->plugin_storage.count(kXitaoPipelineWiredKey)) {
        return;
    }
    ctx->plugin_storage[kXitaoPipelineWiredKey] = true;
    for (int owner = 0; owner < 2; ++owner) {
         
        for (const auto& [phase, sign] : {std::pair{DamagePhase::GUARD_DETECT, 1},
                                          std::pair{DamagePhase::DETECT, -1}}) {
            ctx->register_default_damage_effect(
                phase, owner, DamageEffectCategory::AMP,
                [sign = sign](BattleContext* c, int bucket_owner) {
                    const DamageSnapshot& d = c->resolvedDamage;
                    if (d.attackerId == bucket_owner && d.isRed) {
                        c->ws.damage_add_pct[bucket_owner] +=
                            sign * xitao_zhanyi_stacks(c->getPet(bucket_owner)) * 5;
                    }
                });
        }
         
        ctx->register_default_pink_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [](BattleContext* c, int bucket_owner) {
                PinkDamageResolved& r = c->resolvedPink;
                if (r.target != bucket_owner || r.final <= 0) {
                    return;
                }
                const int n = xitao_zhanyi_stacks(c->getPet(bucket_owner));
                if (n > 0) {
                    r.final = r.final * (100 - n * 4) / 100;
                    if (r.final < 0) {
                        r.final = 0;
                    }
                }
            });
    }
}

 
EffectResult xitao_enter(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !xitao_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    ensure_zhanyi_wiring(ctx);
    grant_heal_block_ticket(ctx, side);
    return EffectResult::kOk;
}

 
EffectResult xitao_round_start(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !xitao_on_stage(ctx, side) || !g_core
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, 1 - side, static_cast<int>(AbnormalStatusId::Burn),
                           -1, side);
    return EffectResult::kOk;
}

 
EffectResult xitao_round_end(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !xitao_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
     
    if (is_burn_effective(ctx, opp) && g_core && g_core->deal_true_damage) {
        const int stacks = xitao_zhanyi_stacks(ctx->getPet(side));
        if (stacks > 0) {
            g_core->deal_true_damage(ctx, opp, stacks * 10, side);
        }
    }
     
     
    ElfPet& host = ctx->getPet(side);
    int fire_off_field = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[side]) {
            continue;
        }
        const ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        if (!ctx->is_vanished(side, slot)
            && (pet.elementalAttributes[0] == kElementFire
                || pet.elementalAttributes[1] == kElementFire)) {
            ++fire_off_field;
        }
    }
    const int before = xitao_zhanyi_stacks(host);
    const int after = before + 2 + fire_off_field;
    xitao_set_zhanyi_stacks(host, after);
     
    if (!xitao_has_destiny_guard(host) && after >= kZhanYiDestinyThreshold) {
        xitao_set_destiny_guard(host);
        xitao_apply_destiny_guard(host);
    }
    return EffectResult::kOk;
}

 
void xitao_exit(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    const int key = kXitaoHealBlockTicketBase + owner;
    if (auto it = ctx->plugin_storage.find(key); it != ctx->plugin_storage.end()) {
        ctx->revoke_immunity(owner, any_int_or(it->second));
        ctx->plugin_storage.erase(it);
    }
}

}   

SOUL_PROGRAM(kXitaoMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &xitao_enter,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &xitao_round_start,
                               false,  false, SoulScope::STAGE),
               
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &xitao_round_end,
                               false,  false, SoulScope::STAGE)});
SOUL_MARK_HOOKS(kXitaoMarkId, nullptr, &xitao_exit);
