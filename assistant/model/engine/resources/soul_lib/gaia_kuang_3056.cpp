 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../gaia_runtime.h"

namespace {

 
bool chose_skill_this_round(const BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->roundChoice[side][0] == 1;
}

bool gaia_on_stage(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kGaiaPetId;
}

 
 
 
bool gaia_hit_in_battle_stage(int state) {
    return state >= static_cast<int>(State::BATTLE_ROUND_START)
        && state <= static_cast<int>(State::BATTLE_SECOND_MOVER_DEATH)
        && state != static_cast<int>(State::BATTLE_ROUND_END);
}

 
 
bool gaia_reflect_on_death(BattleContext* c, int side, int slot, int actor, DefeatCause cause) {
     
    if (cause != DefeatCause::DAMAGE || actor < 0 || actor > 1 || actor == side) {
        return false;
    }
     
     
    if (c->getPet(actor).hp <= 0) return false;
    const BattleContext::LastLandedHit& hit = c->last_landed_hit[side][slot];
     
     
    if (!hit.valid || hit.amount <= 0 || !gaia_hit_in_battle_stage(hit.state)
        || hit.round != c->roundCount || hit.round_skill_damage <= 0) {
        return false;
    }
    const int reflect_amount = hit.round_skill_damage;
     
    c->plugin_storage[kGaiaPubReflectBase + actor] = side;
     
     
    if (g_core && g_core->deal_true_damage) {
        g_core->deal_true_damage(c, actor, reflect_amount, side);
    }
     
     
     
     
     
    c->plugin_storage[kGaiaResolvingKey + side] = 1;
    if (g_core && g_core->defeat_pet && c->getPet(actor).hp <= 0) {
        g_core->defeat_pet(c, actor, c->on_stage[actor], side, DefeatCause::DAMAGE);
    }
    c->plugin_storage.erase(kGaiaResolvingKey + side);
    if (c->getPet(actor).hp > 0) {
         
        c->plugin_storage.erase(kGaiaPubReflectBase + actor);
        return false;
    }
     
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(c, side, 1);
    }
    if (c->getPet(side).hp > 0) {
         
        c->plugin_storage.erase(kGaiaPubReflectBase + actor);
        return true;
    }
     
     
    if (g_core && g_core->defeat_pet
        && c->pet_death_notified[actor][c->on_stage[actor]]) {
        c->pet_death_notified[actor][c->on_stage[actor]] = false;
        g_core->defeat_pet(c, actor, c->on_stage[actor], side, DefeatCause::DAMAGE);
    }
    return false;
}

 
bool gaia_anti_mutual_pull(BattleContext* c, int side, int slot) {
    auto it = c->plugin_storage.find(kGaiaPubReflectBase + side);
    if (it == c->plugin_storage.end()) {
        return false;
    }
    const int gaia_side = any_int_or(it->second);
    if (gaia_side < 0 || gaia_side > 1) {
        c->plugin_storage.erase(it);
        return false;
    }
     
     
     
     
    if (c->plugin_storage.count(kGaiaResolvingKey + gaia_side)) {
        return false;
    }
    ElfPet& gaia = c->seerRobot[gaia_side].elfPets[c->on_stage[gaia_side]];
    if (gaia.hp > 0) {
         
        c->plugin_storage.erase(it);
        return false;
    }
     
    c->plugin_storage.erase(it);
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(c, side, 1);
    }
    return c->getPet(side).hp > 0;
}

 
 
int gaia_register_death_interceptor(BattleContext* ctx) {
    if (!ctx || !g_core || !g_core->register_death_interceptor) {
        return 0;
    }
    DeathInterceptor ic;
    ic.source_effect_id = kGaiaMarkId;
    ic.owner = -1;                
    ic.sees_hp_consume = false;   
    ic.fn = [](BattleContext* c, int side, int slot, int actor, DefeatCause cause) -> bool {
        if (!c || side < 0 || side > 1 || slot < 0 || slot >= 6) {
            return false;
        }
        if (c->seerRobot[side].elfPets[slot].id == kGaiaPetId) {
            return gaia_reflect_on_death(c, side, slot, actor, cause);
        }
        return gaia_anti_mutual_pull(c, side, slot);
    };
    g_core->register_death_interceptor(ctx, ic);
    return 1;
}

 
EffectResult gaia_enter(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !gaia_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (gaia_interceptor_guard(ctx->getPet(side)) == 0) {
        gaia_set_interceptor_guard(ctx->getPet(side), gaia_register_death_interceptor(ctx));
    }
    return EffectResult::kOk;
}

 
EffectResult gaia_round_end(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !gaia_on_stage(ctx, side) || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(side);
    if (host.hp <= 0 || !gaia_has_acted_on_stage(host)) {
        return EffectResult::kOk;    
    }
    g_core->heal_amount(ctx, side, resolve_pet_max_hp(host) / 3);
    return EffectResult::kOk;
}

 
EffectResult gaia_after_action(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !gaia_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
     
     
    if (chose_skill_this_round(ctx, side) && ctx->ws.skill_exec_result[side] != SkillExecResult::SKILL_INVALID) {
        gaia_set_acted_on_stage(ctx->getPet(side));
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kGaiaMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &gaia_enter,
                               false,  true, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &gaia_round_end,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &gaia_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &gaia_after_action,
                               false,  false, SoulScope::STAGE)});
