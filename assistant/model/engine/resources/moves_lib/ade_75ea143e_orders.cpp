#include "common.h"
#include "../ade_75ea143e_orders.h"
namespace {
 
template<int id> EffectResult remember(BattleContext* c,const EffectArgs& a){
    auto& p=c->getPet(a.int_args[0]);
    if(p.soulMark.id==2198)p.on_stage_storage[orders16::selected]=id;
    return EffectResult::kOk;
}
}
static EffectResult ade_75ea143e_2111(BattleContext* c,const EffectArgs& a){return remember<2111>(c,a);}
SKILL_EFFECT(2111,ade_75ea143e_2111)
static EffectResult ade_75ea143e_2112(BattleContext* c,const EffectArgs& a){return remember<2112>(c,a);}
SKILL_EFFECT(2112,ade_75ea143e_2112)
static EffectResult ade_75ea143e_2113(BattleContext* c,const EffectArgs& a){return remember<2113>(c,a);}
SKILL_EFFECT(2113,ade_75ea143e_2113)
static EffectResult ade_75ea143e_2114(BattleContext* c,const EffectArgs& a){return remember<2114>(c,a);}
SKILL_EFFECT(2114,ade_75ea143e_2114)
static EffectResult ade_75ea143e_2115(BattleContext* c,const EffectArgs& a){return remember<2115>(c,a);}
SKILL_EFFECT(2115,ade_75ea143e_2115)
