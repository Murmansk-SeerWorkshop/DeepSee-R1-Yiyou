 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {


 
 
constexpr int kZhaoxiPets[] = {4853, 1400786};
bool is_valid_slot(int slot) {
    return slot >= 0 && slot < 4;
}

EffectResult soulmark_canglan_apply_eternal_tears(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }

    const int owner = a.owner;
    const int target = a.opp;
    const int stacks = a.row_or(0, 4);
    ElfPet& defender = ctx->seerRobot[target].elfPets[ctx->on_stage[target]];

    add_mark_stacks(defender, kMarkNameEternalTear, stacks);
    sync_eternal_tear_suppress_mask(defender);   
    return EffectResult::kOk;
}

EffectResult soulmark_canglan_on_death_cleanup_tears(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }

    const int owner = resolve_owner_from_args(ctx, args);
    const int target = 1 - owner;
    clear_mark_from_all_pets(ctx->seerRobot[target], kMarkNameEternalTear);
    return EffectResult::kOk;
}

 











EffectResult soulmark_zhaoxi_operation_rewrite(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }

     
    constexpr int kActionChoosePet = 0;
    constexpr int kActionSelectSkill = 1;

     
    if (ctx->roundChoice[owner][0] != kActionChoosePet) {
        return EffectResult::kOk;
    }

    const int target_slot = ctx->roundChoice[owner][1];
    if (target_slot < 0 || target_slot >= 6) {
        return EffectResult::kOk;
    }
    const ElfPet& target_pet = ctx->seerRobot[owner].elfPets[target_slot];
    if (target_pet.hp <= 0) {
        return EffectResult::kOk;
    }

    bool is_zhaoxi_pet = false;
    for (int id : kZhaoxiPets) {
        if (target_pet.id == id) {
            is_zhaoxi_pet = true;
            break;
        }
    }
    if (!is_zhaoxi_pet) {
        return EffectResult::kOk;
    }

     
    ctx->roundChoice[owner][0] = kActionSelectSkill;
    ctx->roundChoice[owner][1] = 0;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 

 
     
     
     
     
     
    SOUL_MARK_TYPED(9901004, soulmark_canglan_apply_eternal_tears);
    SOUL_MARK(9901005, soulmark_canglan_on_death_cleanup_tears);
    SOUL_MARK(9901006, soulmark_zhaoxi_operation_rewrite);   

}   
