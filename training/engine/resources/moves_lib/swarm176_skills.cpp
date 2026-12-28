// effect_info 1251、2313、2286、2177。
// https://wiki.biligame.com/seer/精灵:3567
// https://wiki.biligame.com/seer/精灵:4105
// https://wiki.biligame.com/seer/精灵:3964
#include "limited_skill.h"
namespace {
using C=BattleContext;
using A=const EffectArgs&;
constexpr auto ok=EffectResult::kOk;
constexpr int wild=1760010, cuts=1760011, low=1760008;

EffectResult first(C* c,A a){
    int s=a.int_args[0];
    if(c->getPet(s).hp<200)c->ws.guaranteed_first[s]=true;
    return ok;
}

EffectResult insight(C* c,A a){
    int s=a.int_args[0];
    // 盔登记的目标为攻击者，570 被穿后保留。无盔才有吸取。
    if(!c->rule_center_.has_seal_kind(s,SealKind::SEAL_ATTACK,c->roundCount)&&
       !c->rule_center_.has_seal_kind(s,SealKind::SEAL_ALL,c->roundCount))
        g_core->drain_hp(c,s,1-s,a.int_args[2]);
    return ok;
}

void cut(C* c,int s,int points){
    auto& p=c->getPet(s);
    auto it=p.on_stage_storage.find(low);
    if(p.soulMark.id==1564&&it!=p.on_stage_storage.end()&&any_int_or(it->second,-1)==c->roundCount)
        points+=points*p.soulMark.args.owned_int_args.at(4)/100;
    g_core->reduce_max_hp_flat(c,1-s,c->on_stage[1-s],points,1);
}
EffectResult mourning(C* c,A a){
    const int s=a.int_args[0],t=1-s;
    c->getPet(s).on_stage_storage[cuts]=a.int_args[2];
    // 两类消除共享次数。换掉受术精灵后，旧目标的次数不传递给接替者。
    for(auto type:{EventType::EVENT_BREAK,EventType::EVENT_STAT_BOOSTS_LOST})
        limited_skill::watch(c,s,2286,type,WatcherScope::ON_STAGE,0,
            [s,t,generation=c->watcher_valid_id[t],amount=a.int_args[3]](C* b,const BattleEvent& e){
                if(b->watcher_valid_id[t]!=generation)return true;
                if(e.target!=t||(e.type==EventType::EVENT_STAT_BOOSTS_LOST&&e.stat_loss_kind!=0))return false;
                auto& mem=b->getPet(s).on_stage_storage[cuts];
                int n=any_int_or(mem);
                if(n>0){mem=--n;cut(b,s,amount);}
                return n==0;
            });
    return ok;
}


EffectResult wildTick(C* c,A a){
    int s=a.int_args[0],t=1-s;
    int i=c->roundChoice[s][1];
    if(c->roundChoice[s][0]!=1||i<0||i>=5)return ok;
    const bool attack=c->getPet(s).skills[i].type!=SkillType::Attribute;
    const bool upgraded=any_int_or(c->getPet(s).on_stage_storage[wild])==2;
    if(c->currentState==State::BATTLE_FIRST_MOVE_RIGHT){
        if(attack)++c->ws.preemptive_level[s];
        if(upgraded){
            auto stat=NumericalPropertyIndex::SPEED;
            c->ws.speed_ignore_points[t]+=c->ws.getTempAbilityValue(t,stat)-c->ws.getTempAbilityValue(t,stat,true);
        }
    }else{
        if(attack)c->ws.damage_add_pct[s]+=50;
        if(upgraded){
            c->ws.boost_pierced[t]=true;
            auto gate=attack?RuleCategory::PENETRATE_ATTACK:RuleCategory::PENETRATE_ATTRIBUTE;
            c->rule_center_.grant_penetrate(s,gate,s,1,true,false,0,1,c->roundCount,
                EffectScope::ON_STAGE,2177,c->round_effect_valid_id[s]);
        }
    }
    return ok;
}
EffectResult wilderness(C* c,A a){
    int s=a.int_args[0];
    auto& m=c->getPet(s).on_stage_storage[wild];
    if(any_int_or(m)>0){m=2;return ok;}
    m=1;
    for(auto st:{State::BATTLE_FIRST_MOVE_RIGHT,State::BATTLE_FIRST_BEFORE_SKILL_HIT,State::BATTLE_SECOND_BEFORE_SKILL_HIT}){
        Effect e(2177,0,s,-1,EffectArgs(std::vector<int>{s}),wildTick);
        auto tick=std::make_unique<ContinuousEffect>(e,st,s,-1,c->roundCount);
        tick->source_id_=2177;
        c->register_skill_effect(st,s,std::move(tick));
    }
    limited_skill::watch(c,s,2177,EventType::EVENT_HIT,WatcherScope::ON_STAGE,0,
        [s](C* b,const BattleEvent& e){
            if(e.actor==s&&b->ws.skill_type_view[s]!=int(SkillType::Attribute))cut(b,s,20);
            return false;
        });
    return ok;
}
}
SKILL_EFFECT(1251,first)
SKILL_EFFECT(2313,insight)
SKILL_EFFECT(2286,mourning)
SKILL_EFFECT(2177,wilderness)
