 
#include "common.h"
#include "sv_261be166_maze.cpp"
namespace {
EffectResult boostedStatus(BattleContext* ctx,const EffectArgs& a) {
    EFFECT_ARG_GUARD(ctx && a.int_args && a.int_count>=4,1333,a,"自身、对手、概率、异常");
    const int s=a.int_args[0],t=a.int_args[1];
    for(int i=0;i<6;++i) {
        if (ctx->ability_levels[s][i]<=0) continue;
        g_core->apply_anomaly_checked(ctx,t,a.int_args[3],random_anomaly_duration(),
                                      s,a.int_args[2],ChanceSource::Skill);
        break;
    }
    return EffectResult::kOk;
}
EffectResult healthyTarget(BattleContext* ctx,const EffectArgs& a) {
    EFFECT_ARG_GUARD(ctx && a.int_args && a.int_count>=2,1805,a,"自身、对手");
    if (!ctx->has_any_active_abnormal_status(a.int_args[1])) amp_extra(ctx,a.int_args[0],100);
    return EffectResult::kOk;
}
EffectResult foxDance(BattleContext* ctx,const EffectArgs& a) {
    EFFECT_ARG_GUARD(ctx && a.int_args && a.int_count>=2,1806,a,"自身、对手");
    const int s=a.int_args[0],t=a.int_args[1];
    auto& target=ctx->getPet(t);
    if (target.gender!=Gender::MALE) {
        g_core->heal_amount(ctx,s,max_hp_of(ctx,s));
    } else if (target.on_stage_storage.count(sv_261be166_maze::key)) {
        ctx->ws.skill_pp_cost_multiplier[s]=0;
    } else {
         
        const auto& soul=ctx->getPet(s).soulMark;
        sv_261be166_maze::apply(ctx,t,soul.id==1958 ? soul.args.owned_int_args.at(5) : 120);
    }
    return EffectResult::kOk;
}
}
SKILL_EFFECT(1333,boostedStatus)
SKILL_EFFECT(1805,healthyTarget)
SKILL_EFFECT(1806,foxDance)
