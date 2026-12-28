#ifndef BURN_PERCEPTION_H
#define BURN_PERCEPTION_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <abnormal-system/abnormal-types.h>
#include <fsm/battleContext.h>

 
constexpr int kVirtualBurnSourcePetId = 4875;

 
inline bool is_real_burn(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    return ctx->roundCount
        < ctx->abnormal_status_end_round[side][static_cast<int>(AbnormalStatusId::Burn)];
}

 
 
inline bool opposing_party_has_alive_yanshou(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const int opp = 1 - side;
    for (const ElfPet& pet : ctx->seerRobot[opp].elfPets) {
        if (pet.id == kVirtualBurnSourcePetId && pet.hp > 0
            && pet.numericalBase[NumericalPropertyIndex::HP] > 0) {
            return true;
        }
    }
    return false;
}

 
 
 
inline bool has_virtual_burn(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    if (!opposing_party_has_alive_yanshou(ctx, side)) {
        return false;
    }
    const int slot = ctx->on_stage[side];
    if (slot < 0 || slot > 5) {
        return false;
    }
     
     
    const auto& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.soulMark.id == 2115) {
        auto held = [](const auto& state, int key) {
            auto it = state.find(key);
            const int* value = it == state.end() ? nullptr : std::any_cast<int>(&it->second);
            return value && *value > 0;
        };
        if (held(pet.soulmark_storage, 4503) || held(pet.on_stage_storage, 4504))
            return true;
    }
    return ctx->is_immune(side, ImmunityType::STAT_DROP, ctx->currentState);
}

 
 
inline bool is_burn_effective(const BattleContext* ctx, int side) {
    return is_real_burn(ctx, side) || has_virtual_burn(ctx, side);
}

 
inline bool is_burn_all(const BattleContext* ctx, int side) {
    return is_burn_effective(ctx, side);
}

#endif  
