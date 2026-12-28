 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1871AmountBase = 991871100;    
constexpr int k1871GateBase = 991871200;      

 
int j295_max_hp_of(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

void j295_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

}   

 
 
EffectResult effect_1871_maxhp_diff_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1871, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1871, args,
                     "1871 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1871, args, "需要 owner/target ∈ {0,1}");
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(opp);
     
    if (self.hp >= foe.hp) {
        j295_set_storage(ctx, k1871GateBase + owner, 0);
        j295_set_storage(ctx, k1871AmountBase + owner, 0);
        return EffectResult::kOk;
    }
    j295_set_storage(ctx, k1871GateBase + owner, 1);
    const int diff = j295_max_hp_of(self) - j295_max_hp_of(foe);
    const int amount = diff >= 0 ? diff : -diff;    
    j295_set_storage(ctx, k1871AmountBase + owner, amount);
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
     
    ctx->getPet(owner).shield_bank_.add( 0, amount,  187100 + owner,
                                         0);
    return EffectResult::kOk;
}

SKILL_EFFECT(1871, effect_1871_maxhp_diff_shield)
