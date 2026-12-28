 
#include "common.h"
#include "../absorb.h"
#include "../ade_314c14b8_dust.h"
namespace {
 
EffectResult settle_drain(BattleContext* ctx,const EffectArgs& a){
    int s=a.int_args[0],t=1-s;
    if(ctx->on_stage[t]!=a.int_args[1] || ctx->getPet(t).hp<=0 || ctx->getPet(s).hp<=0)
        return EffectResult::kOk;
    bool sick=false;
    for(int i=0;i<=kOfficialAbnormalStatusMaxId&&!sick;i++)sick=g_core->has_active_anomaly(ctx,t,i);
    if(sick){
         
        const bool pierce=ctx->ws.ignore_shield[s];
        ctx->ws.ignore_shield[s]=false;
        absorb_hp::take(ctx,s,t,a.int_args[2],DamageKind::FIXED);
        ctx->ws.ignore_shield[s]=pierce;
    }
    else {
         
        const int before=ctx->getPet(t).hp;
        g_core->deal_true_damage(ctx,t,a.int_args[2],s);
        const int lost=before-std::max(0,ctx->getPet(t).hp);
        if(lost>0)g_core->heal_amount(ctx,s,lost);
    }
    return EffectResult::kOk;
}
EffectResult drain(BattleContext* ctx,const EffectArgs& a){
    EFFECT_ARG_GUARD(a.int_count>=3,2354,a,"缺吸取数值");
    const int s=a.int_args[0];
    const auto st=acting_side_is_first(ctx)?State::BATTLE_FIRST_AFTER_ACTION:State::BATTLE_SECOND_AFTER_ACTION;
    Effect e(2354,0,s,0,EffectArgs(std::vector<int>{s,ctx->on_stage[1-s],a.int_args[2]}),&settle_drain);
    auto node=std::make_unique<ContinuousEffect>(e,st,s,1,ctx->roundCount);
    node->once_=true;
    ctx->register_skill_effect(st,s,std::move(node));
    return EffectResult::kOk;
}
EffectResult awaken(BattleContext* ctx,const EffectArgs& a){
    EFFECT_ARG_GUARD(a.int_count>=3,1787,a,"缺次数");
    ade_314c14b8_dust::give(ctx,a.int_args[0],1787,a.int_args[2]);
    return EffectResult::kOk;
}
EffectResult grant(BattleContext* ctx,const EffectArgs& a){
    ade_314c14b8_dust::give(ctx,a.int_args[0],2439,1);
    return EffectResult::kOk;
}
SKILL_EFFECT(2354,drain)
SKILL_EFFECT(1787,awaken)
SKILL_EFFECT(2439,grant)
}
STATE_DISPLAY(1787,"黯天之尘剩余攻击次数","int")
STATE_DISPLAY(2439,"黯穹之尘","int")
STATE_DISPLAY(2439001,"尘效果在场监听","bool")
