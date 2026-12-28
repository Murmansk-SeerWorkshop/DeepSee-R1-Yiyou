 
#include "late_defeat_seal_116A.h"
namespace {
EffectResult seal_after_ko(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0];
    late_defeat_seal::arm(c,s,2012);
    return EffectResult::kOk;
}
}
SKILL_EFFECT(2012,seal_after_ko)
