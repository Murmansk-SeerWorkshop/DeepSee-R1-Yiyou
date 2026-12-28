#pragma once
#include "mistike_wuxiang_19.h"
namespace add03 {
using namespace souls19;
inline int pp(Match& m,int s,int i){return m.front(s)["skills"][i]["pp"];}
inline void check(int id,const std::string& label,int expected,int got){
    eq(id,false,label,expected,got);
}
inline ElfPet host(int id,int mark,int move,int speed=500,int hp=12000,int atk=200){
    return make_pet(id,"主试",{move,kHit,kUp,20027,move},speed,atk,hp,
                    mark?official_mark(id,mark):SoulMark{});
}
inline void ail(Match& m,int s,int id){
    m.ctx().set_abnormal_status_end_round(s,id,m.ctx().roundCount+5);
}
inline void casts(int id,int mark,int fifth,std::initializer_list<int> moves){
    for(int move:moves) for(bool bench:{false,true}){
        auto p=host(id,mark,move,bench?100:500);
        p.skills[4]=Skills(fifth);
        Match m(bench?team(plain(3),p):team(p,plain(3)),lineup(plain()));
        if(bench)m.play(11,kPass);
        int before=pp(m,0,0);
        m.play(0,1);
        std::cerr<<"CAST "<<id<<" "<<move<<" bench="<<bench<<" first="<<m.first()
                 <<" pp="<<before<<"->"<<pp(m,0,0)<<" self="<<m.front(0).dump()
                 <<" foe="<<m.front(1).dump()<<"\n";
        check(move,"在场",id,m.front(0)["id"]);
    }
}
}

namespace add03 {
// 调试台同一条装配路径，仅对指定技能摘掉一个词条。对照组不改参数和种子。
inline ElfPet without(ElfPet p,int effect){
    const auto mon=official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    REQUIRE(mon);
    DisabledEffects disabled;
    if(effect)disabled.skill_effects.push_back(effect);
    p.skills[0]=Skills(p.skills[0].id,*mon,{},disabled);
    return p;
}
}
