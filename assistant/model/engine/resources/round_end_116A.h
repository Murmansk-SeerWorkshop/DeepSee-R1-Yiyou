#pragma once
#include <fsm/battleContext.h>

 
 
namespace before_countdown {
inline void enqueue(BattleContext* c,int s,int source,EffectFn run) {
    constexpr State when=State::BATTLE_OLD_ROUND_END_1;
    Effect fx(source,0,s,-1,EffectArgs(std::vector<int>{s,c->on_stage[s]}),run);
    auto once=std::make_unique<ContinuousEffect>(fx,when,s,-1,c->roundCount);
    once->once_=true;
    once->scope_=EffectScope::ON_STAGE;
    once->source_id_=source;
    c->passive_effects.register_effect(when,s,std::move(once),c->round_effect_valid_id[s]);
}
}
