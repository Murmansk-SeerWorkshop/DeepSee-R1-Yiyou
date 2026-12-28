#ifndef SUIT_LIB_COMMON_H
#define SUIT_LIB_COMMON_H

 
 
 
 
 
 
 
 
 

#include <effects/effect.h>
#include <effects/event_center.h>
#include <effects/damage_pipeline.h>
#include <effects/pink_damage_pipeline.h>
#include <fsm/battleContext.h>
#include <plugin/plugin_interface.h>
#include <plugin/suit_reg.h>
#include <plugin/core_api.h>
#include <abnormal-system/abnormal-types.h>

#include <cstdlib>
#include <vector>
#include <any>
 
 
 
inline int any_int_or(const std::any& a, int fallback = 0) {
    if (const int* p = std::any_cast<int>(&a)) {
        return *p;
    }
    return fallback;
}


 
inline const CoreApi* g_core = nullptr;

inline int resolve_owner_from_args(BattleContext* ctx, const EffectArgs& args) {
    if (args.int_args && args.int_count >= 1) {
        const int owner = args.int_args[0];
        if (owner == 0 || owner == 1) {
            return owner;
        }
    }
    return 0;
}

 
inline ElfPet& on_stage_pet(BattleContext* ctx, int side) {
    return ctx->seerRobot[side].elfPets[ctx->on_stage[side]];
}

 
inline int resolve_pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

#endif   
