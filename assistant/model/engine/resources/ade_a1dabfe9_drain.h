#pragma once
#include "absorb.h"
 
namespace ade_a1dabfe9 {
inline void drainPercent(BattleContext* c,int s,int amount){
    absorb_hp::take(c,s,1-s,amount,DamageKind::PERCENT_VALUE);
}
}
