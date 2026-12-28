 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

void weiyue_4510_stat_modify(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    const int atk = pet.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK];
    const int spatk = pet.numericalProperties[NumericalPropertyIndex::SPECIAL_ATTACK];
    const int lower = std::min(atk, spatk);
    pet.numericalProperties[NumericalPropertyIndex::DEFENSE] = lower;
    pet.numericalProperties[NumericalPropertyIndex::SPECIAL_DEFENSE] = lower;
}

}   

 
 
SOUL_PRE_BATTLE(2107, PreBattlePhase::STAT_MODIFY, weiyue_4510_stat_modify);
