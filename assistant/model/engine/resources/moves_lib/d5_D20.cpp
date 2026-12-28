 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kSkillMingding = 28328;   
 
constexpr int kScaleR = 4501;
constexpr int kScaleY = 4502;
constexpr int kScaleB = 4503;
constexpr int kHeldOnce = 4510;         
constexpr int kWatcherArmed = 4511;     

 
int pet_int(const ElfPet& pet, int key, int def = 0) {
    const auto it = pet.soulmark_storage.find(key);
    if (it == pet.soulmark_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}
void set_pet_int(ElfPet& pet, int key, int value) {
    pet.soulmark_storage[key] = value;
}

bool has_scale(const ElfPet& pet, int key) {
    return pet_int(pet, key) > 0;
}
bool has_any_scale(const ElfPet& pet) {
    return has_scale(pet, kScaleR) || has_scale(pet, kScaleY) || has_scale(pet, kScaleB);
}

 
 
 
EffectResult effect_1995_unlock_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int side = args.int_args[0];
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        bool carrier_locked = false;
        for (const Skills& s : pet.skills) {
            if (s.id == kSkillMingding && s.is_locked) {
                carrier_locked = true;
                break;
            }
        }
        if (!carrier_locked) {
            continue;    
        }
        if (has_any_scale(pet)) {
            set_pet_int(pet, kHeldOnce, 1);
            continue;    
        }
        if (pet_int(pet, kHeldOnce) <= 0) {
            continue;    
        }
        for (Skills& s : pet.skills) {
            if (s.id == kSkillMingding) {
                s.is_locked = false;    
            }
        }
    }
    return EffectResult::kOk;
}

 
 
void carry_1995_arm_lock_and_watch(BattleContext* ctx, int owner, int skill_slot,
                                   int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    bool any_carrier = false;
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        for (Skills& s : pet.skills) {
            if (s.id == kSkillMingding) {
                s.is_locked = true;    
                any_carrier = true;
            }
        }
    }
    if (!any_carrier) {
        return;
    }
    const int key = kWatcherArmed + owner;
    if (ctx->plugin_storage.count(key)) {
        return;    
    }
    ctx->plugin_storage[key] = 1;
    Effect e(1995, 0, owner, -1, EffectArgs(std::vector<int>{owner}), &effect_1995_unlock_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_END, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 1995;
    ce->scope_ = EffectScope::TEAM;    
    ctx->register_skill_effect(State::BATTLE_ROUND_END, owner, std::move(ce));
}

 
EffectResult effect_1995_release_scales(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1995, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 2, 1995, args, "需要 [owner,target]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1995, args,
                     "owner/target 越界");

    ElfPet& self = ctx->getPet(owner);

     
    int released = 0;
    for (const int key : {kScaleR, kScaleY, kScaleB}) {
        if (has_scale(self, key)) {
            set_pet_int(self, key, 0);
            ++released;
        }
    }
    if (released > 0) {

         
         
         
         
         
         
         
        ctx->grant_immunity(owner, ImmunityType::BREAK, coverage_all(),  0,
                             released,  0,
                             false, EffectScope::ON_STAGE,
                             0,  1995);
         
        ctx->grant_immunity(owner, ImmunityType::STAT_CLEAR, coverage_all(), 0, released, 0,
                            false, EffectScope::ON_STAGE, 0, 1995);
         
        ctx->grant_immunity(opp, ImmunityType::STAT_DROP_LOCK, coverage_all(), 0, released, 0,
                            false, EffectScope::ON_STAGE, 0, 1995);

    }
     
    if (!self.on_stage_storage.erase(4504)) {
        return EffectResult::kOk;
    }
    self.soulmark_storage.erase(4508);    
    g_core->break_round_effects(ctx, opp);
    g_core->clear_stat_boosts_as(ctx, opp, owner);
    ctx->getPet(opp).shield_bank_.clear();
    ctx->getPet(opp).hood_bank_.clear();
     
    ctx->grant_attack_boost(owner,  1995,  1,  100, BattleContext::BoostConsumption::AfterDamage, BattleContext::BoostStage::General);
     
    if (g_core && g_core->fixed_damage && ctx->getPet(opp).hp > 0) {
        (void)g_core->fixed_damage(ctx, opp, 300);
    }
     
    if (g_core && g_core->deal_pink_damage && ctx->getPet(opp).hp > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, max_hp_of(ctx, owner) * 30 / 100,
                                       DamageKind::PERCENT_VALUE, owner);
    }
     
     
    if (g_core && g_core->attach_random_anomalies && ctx->getPet(opp).hp > 0) {
        (void)g_core->attach_random_anomalies(ctx, opp, anomaly_pool_control(),
                                               2,  100, owner,
                                              ChanceSource::Skill);
    }
     
    if (g_core && g_core->stat_drop) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(ctx, opp, i, 2, owner);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1995, effect_1995_release_scales);
CARRY_EFFECT(1995, carry_1995_arm_lock_and_watch);
