 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kGateArmKey = 990819700;    
                                          
                                          
                                          

 
EffectResult k361_819_round_end_invert(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 819)) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[owner][i];
        if (lv < 0 && g_core && g_core->stat_change) {
            (void)g_core->stat_change(ctx, owner, i, -2 * lv);    
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k361_819_round_start_gate(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 819)) {
        return EffectResult::kOk;
    }
    bool boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            boosted = true;
            break;
        }
    }
    ctx->plugin_storage[kGateArmKey + owner] = boosted ? 1 : 0;    
    return EffectResult::kOk;
}

 
EffectResult k361_819_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& pet = ctx->getPet(owner);
    constexpr int kEpochKey = 819 * 100 + 9;
    auto it = pet.soulmark_storage.find(kEpochKey);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(kEpochKey, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
     
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, 819);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int threshold = db.size() > 0 ? db[0] : 0;
    const int reflect_mult = db.size() > 1 ? db[1] : 1;
    if (threshold <= 0 || reflect_mult <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [owner, threshold, reflect_mult](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (bucket_owner != owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 819)) {
                return;
            }
             
            auto gate = c->plugin_storage.find(kGateArmKey + owner);
            if (gate == c->plugin_storage.end() || any_int_or(gate->second, 0) != 1) {
                return;
            }
            if (d.final <= threshold) {
                return;    
            }
            const int incoming = d.final;    
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
            if (d.attackerId >= 0 && d.attackerId <= 1 && g_core
                && g_core->deal_pink_damage) {
                const int reflected = incoming * reflect_mult;
                if (reflected > 0) {
                    g_core->deal_pink_damage(c, d.attackerId, reflected,
                                             DamageKind::FIXED, bucket_owner);
                }
            }
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(819, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k361_819_arm,
                              false,  true),
                   SOUL_NODE(State::BATTLE_ROUND_START, &k361_819_round_start_gate),
                   SOUL_NODE(State::BATTLE_ROUND_END, &k361_819_round_end_invert)});
