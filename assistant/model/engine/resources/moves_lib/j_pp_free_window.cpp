 
 
 
 
 
 
 
 
 
 
 
#include "limited_skill.h"
namespace {
void clear_pp_window(BattleContext* ctx,int s,int slot){
    for(auto& m:ctx->seerRobot[s].elfPets[slot].skills)m.remove_usability_effect(2232);
}
EffectResult update_pp_window(BattleContext* ctx,const EffectArgs& a){
    int s=a.int_args[0];
    if(ctx->roundCount>=a.int_args[1])clear_pp_window(ctx,s,ctx->on_stage[s]);
    else for(auto& m:ctx->getPet(s).skills)m.register_usability_effect(2232,SkillUsabilityEffectType::IgnorePP);
    return EffectResult::kOk;
}
EffectResult free_pp(BattleContext* ctx,const EffectArgs& a){
    EFFECT_ARG_GUARD(a.int_count>=3,2232,a,"缺回合数");
    int s=a.int_args[0],slot=ctx->on_stage[s],n=a.int_args[2];
    if(n<=0)return EffectResult::kOk;
    State st=State::BATTLE_OLD_ROUND_END_2;
    Effect fx(2232,0,s,n+1,EffectArgs(std::vector<int>{s,ctx->roundCount+n}),update_pp_window);
    auto ce=std::make_unique<ContinuousEffect>(fx,st,s,n+1,ctx->roundCount);
    ce->source_id_=2232;
    ctx->register_skill_effect(st,s,std::move(ce));
    limited_skill::watch(ctx,s,2232,EventType::EVENT_BREAK,WatcherScope::ON_STAGE,n+1,
        [s,slot](BattleContext* b,const BattleEvent& e){
            if(e.target!=s)return false;
            clear_pp_window(b,s,slot);
            return true;
        });
    limited_skill::watch(ctx,s,2232,EventType::EVENT_ENTER_STAGE,WatcherScope::TEAM,n+1,
        [s,slot](BattleContext* b,const BattleEvent& e){
            if(e.actor!=s)return false;
            clear_pp_window(b,s,slot);
            return true;
        });
    return EffectResult::kOk;
}
}
SKILL_EFFECT(2232,free_pp)
