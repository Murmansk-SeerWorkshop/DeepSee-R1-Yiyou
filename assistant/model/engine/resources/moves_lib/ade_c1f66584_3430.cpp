 
#include "common.h"
#include "../ade_c1f66584_shared.h"
namespace {
EffectResult moon(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0],t=1-s;
    if(ade_c1f66584::local(c->getPet(s),2562)==c->roundCount+1){
        g_core->break_round_effects(c,t);
        g_core->apply_anomaly(c,t,a.int_args[2],random_anomaly_duration(),s);
    }
    return EffectResult::kOk;
}
EffectResult moonGuard(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0];
    if(!ade_c1f66584::landed(g_core->apply_anomaly(c,s,a.int_args[3],a.int_args[2],s)))
        c->grant_skill_invalid(s,1-s,c->on_stage[s],2563,SealKind::SEAL_ATTRIBUTE_HIT,0,a.int_args[4],false);
    return EffectResult::kOk;
}
SKILL_EFFECT(2562,moon);
SKILL_EFFECT(2563,moonGuard);
}
