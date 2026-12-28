 
#include "common.h"
#include "../ade_b37e2c67_armor.h"
namespace {
EffectResult sumAtk(BattleContext* c,const EffectArgs& a){
    c->ws.sum_attack_values[a.int_args[0]]=true;
    return EffectResult::kOk;
}
EffectResult protectThought(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0], rounds=a.int_args[2];
    c->event_center_.register_watcher(EventType::EVENT_DEATH,s,c->roundCount,1,false,
        [s,rounds](BattleContext* b,const BattleEvent& e){
            if(e.actor==s&&e.target==1-s)b->getPet(s).soulmark_storage[armor04::until]=b->roundCount+rounds;
        },WatcherScope::ON_STAGE,c->watcher_valid_id[s]);
    return EffectResult::kOk;
}
}
SKILL_EFFECT(2554,sumAtk)
SKILL_EFFECT(2555,protectThought)
