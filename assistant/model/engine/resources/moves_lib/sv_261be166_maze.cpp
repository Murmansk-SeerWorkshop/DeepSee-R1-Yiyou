 
 
#include <fsm/battleContext.h>

namespace sv_261be166_maze {
constexpr int key=1880008;

inline void attach(BattleContext* c,int holder,State at,EffectFn fn,int bonus,bool once) {
    Effect e(1958,0,holder,-1,EffectArgs(std::vector<int>{holder,bonus}),fn);
    auto node=std::make_unique<ContinuousEffect>(std::move(e),at,holder,-1,c->roundCount);
    node->source_id_=1958;  
    node->scope_=EffectScope::ON_STAGE;
    node->once_=once;
    c->passive_effects.register_effect(at,holder,std::move(node),c->round_effect_valid_id[holder]);
}

inline EffectResult exposed(BattleContext* c,const EffectArgs& a) {
    const int holder=a.int_args[0];
    c->ws.priority_nullified[holder]=true;
    for(int& v:c->ws.damage_add_extra_mul[1-holder]) if(!v) {v=a.int_args[1];break;}
    return EffectResult::kOk;
}

inline EffectResult checkEnd(BattleContext* c,const EffectArgs& a) {
    const int holder=a.int_args[0];
    auto& mem=c->getPet(holder).on_stage_storage;
    const auto it=mem.find(key);
    if(it==mem.end()) return EffectResult::kOk;
    for(const auto& side:c->ability_levels)
        for(int level:side) if(level!=0) return EffectResult::kOk;
    if(const auto* id=std::any_cast<int>(&it->second)) c->revoke_potion_backlash(*id);
    mem.erase(it);
    c->rule_center_.grant_switch_lock(holder,1958,holder,1,c->roundCount+1);
    attach(c,holder,State::BATTLE_ROUND_START,exposed,a.int_args[1],true);
    return EffectResult::kOk;
}

inline void apply(BattleContext* c,int holder,int bonus) {
    auto& mem=c->getPet(holder).on_stage_storage;
    if(mem.count(key)) return;
    mem[key]=c->rule_center_.grant_potion_backlash(holder,1958,holder,0,c->roundCount);
    attach(c,holder,State::BATTLE_OLD_ROUND_END_2,checkEnd,bonus,false);
}
}  
