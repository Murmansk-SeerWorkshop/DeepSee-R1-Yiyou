 
#include "common.h"
namespace {
EffectResult predatorHit(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0];
    if(is_predator(c,1-s))c->ws.must_hit_grant[s]=true;
    return EffectResult::kOk;
}
}
SKILL_EFFECT(2028,predatorHit)
