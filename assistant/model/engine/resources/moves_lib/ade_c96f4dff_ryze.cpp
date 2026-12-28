 
#include "limited_skill.h"
namespace {
bool apply18(BattleContext* c,int s,int id,int chance){
    auto r=g_core->apply_anomaly_checked(c,1-s,id,random_anomaly_duration(),s,chance,ChanceSource::Skill);
    return r==ApplyAnomalyResult::SUCCESS||r==ApplyAnomalyResult::DURATION_EXTENDED||r==ApplyAnomalyResult::REPLACED_EXISTING;
}
 
 
void relay(BattleContext* c,int s,int chance,int id,int n,int start) {
    const int t=1-s, stage=c->watcher_valid_id[t], epoch=c->round_effect_valid_id[t];
    foe_bound::round(c,s,State::BATTLE_ROUND_START,2403,n,start,{t},
        [](BattleContext*,const EffectArgs&){return EffectResult::kOk;});
    limited_skill::watch(c,t,2403,EventType::EVENT_ENTER_STAGE,WatcherScope::TEAM,
        start+n-c->roundCount,[=](BattleContext* b,const BattleEvent& e) {
            if(e.actor!=t)return false;
            if(b->roundCount<start||b->watcher_valid_id[t]!=stage+1||
               b->round_effect_valid_id[t]!=epoch+1||!apply18(b,s,id,chance))return true;
            relay(b,s,chance,id,n,b->roundCount);
            return false;
        });
}
EffectResult chain(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0],chance=a.int_args[2],id=a.int_args[3],n=a.int_args[4];
    if(n>0&&apply18(c,s,id,chance))relay(c,s,chance,id,n,c->round_effect_start_round(s,n));
    return EffectResult::kOk;
}
EffectResult spear(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0],t=1-s;
    auto& p=c->ws.skill_power_view[s];
     
    const int hp=c->getPet(t).hp;
    if(100LL*hp>1LL*max_hp_of(c,t)*a.int_args[2])
        p=p.value*(100+a.int_args[3])/100;
    return EffectResult::kOk;
}
EffectResult blink(BattleContext* c,const EffectArgs& a){
    int s=a.int_args[0],chance=a.int_args[3],x=a.int_args[4],y=a.int_args[5];
    bool success=false;
    for(int i=0;i<6;++i)success|=g_core->stat_drop(c,1-s,i,a.int_args[2],s)==StatDropResult::SUCCESS;
    if(!success){
        int slot=c->on_stage[1-s],ver=c->watcher_valid_id[1-s];
        c->event_center_.register_watcher(EventType::EVENT_ENTER_STAGE,s,c->roundCount,0,false,
            [=](BattleContext* b,const BattleEvent& e){
                if(e.actor!=1-s||b->watcher_valid_id[1-s]!=ver+1||b->on_stage[1-s]==slot)return;
                apply18(b,s,x,chance);apply18(b,s,y,chance);
            },WatcherScope::ON_STAGE,c->watcher_valid_id[s],2405);
    }
    return EffectResult::kOk;
}
}
SKILL_EFFECT(2403,chain)
SKILL_EFFECT(2404,spear)
SKILL_EFFECT(2405,blink)
