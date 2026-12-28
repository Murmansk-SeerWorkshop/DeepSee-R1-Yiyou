#pragma once
#include "add09_play.h"
#include <db/official_data_repository.h>
namespace add09 {
// 只收服务器给前端的事件带字段。被免疫的施加与实际改变分开统计。
inline void without(ElfPet& p,int slot,int effect){
    const auto mon=official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    REQUIRE(mon.has_value());
    DisabledEffects disabled;
    disabled.skill_effects={effect};
    auto& skill=p.skills[slot];
    int id=skill.id;
    skill=Skills(id,*mon,{},disabled);
    skill.critical_strike_rate=0;
}
struct Trace:Match{
    using Match::Match;
    void turn(int a,int b){
        ctx().enable_tape(true);
        ctx().tape_.clear_delivered();
        play(a,b);
        for(auto& f:ctx().tape_.samples())for(auto& e:f.events){
            if(e.type==EventType::EVENT_TAKE_DAMAGE)
                std::cerr<<"DAMAGE "<<e.actor<<"->"<<e.target<<" kind="<<e.damage_kind<<" amount="<<e.amount<<std::endl;
            if(e.type==EventType::EVENT_SKILL_USED)
                std::cerr<<"USE "<<e.actor<<" "<<e.skill_id<<std::endl;
        }
    }
    int damage(int target,DamageKind kind){
        int sum=0;
        for(auto& f:ctx().tape_.samples())for(auto& e:f.events)
            if(e.type==EventType::EVENT_TAKE_DAMAGE && e.target==target && e.damage_kind==int(kind))sum+=e.amount;
        return sum;
    }
    int events(int target,EventType type){
        int n=0;
        for(auto& f:ctx().tape_.samples())for(auto& e:f.events)if(e.target==target && e.type==type)++n;
        return n;
    }
    bool critical(){return dump().find("\"critHappened\":[true,")!=std::string::npos;}
};
}
