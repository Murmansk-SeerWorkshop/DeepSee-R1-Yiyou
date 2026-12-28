 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
 
EffectResult effect_509_heal_lost_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 509, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 509, args,
                     "509 布局=[owner,target,分母]（int_count>=3）");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 509, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0, 509, args, "需要 分母 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
    const ElfPet& pet = ctx->getPet(owner);
    const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    const int lost = max_hp - pet.hp;
    const int amount = lost / denom;
    (void)g_core->heal_amount(ctx, owner, amount);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(509, effect_509_heal_lost_hp);
