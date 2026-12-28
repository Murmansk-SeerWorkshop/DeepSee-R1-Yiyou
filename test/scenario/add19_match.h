#pragma once
#include "pets_a_actions.h"
namespace add19 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet foe(int speed=100,int hp=30000){
    return make_pet(2,"对照",{10004,20017,14022,20027,37526},speed,100,hp);
}
inline SoulMark upgraded(int id,int effect){
    for(auto& r:official_data::OfficialDataStore::instance().repository().load_soul_mark_displays_by_monster(id)){
        if(r.effect_id!=effect || ((id==4902||id==4915)&&r.come.empty())) continue;
        SoulMark mark(effect,r.come,r.tips_plain,EffectArgs(r.args));
        mark.monster_id=id;
        return mark;
    }
    throw std::runtime_error("missing upgraded mark");
}
// 反弹或免弱单测隔离会直接封锁对手的同招效果。全招见 11907、11931。
inline void isolate_control(ElfPet& p){
    const int move=p.skills[0].id;
    if(move!=29369&&move!=29372)return;
    auto mon=official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    REQUIRE(mon.has_value());
    DisabledEffects mask;mask.skill_effects={move==29369?2176:2096};
    p.skills[0]=Skills(move,*mon,{},mask);
}
inline int pp(Match& m,int s,int i){return m.front(s).at("skills").at(i).at("pp");}
inline void check(const char* label,bool ok){
    std::cerr<<label<<(ok?" OK":" FAIL")<<std::endl;
    failures+=!ok;
}
inline void rounds(int id,int effect,std::array<int,8> pool){
    for(int move:pool){
        std::array<int,5> slots{};
        int n=0;
        if(move!=pool.back()) slots[n++]=move;
        for(int other:pool) if(n<4&&other!=move) slots[n++]=other;
        slots[4]=pool.back();
        for(bool bench:{false,true}){
            auto p=make_pet(id,"实战",slots,500,160,1200,upgraded(id,effect));
            auto a=lineup(p);
            if(bench)std::swap(a[0],a[1]);
            Match m(a,lineup(foe()));
            if(bench)m.play(11,pass);
            std::cerr<<"MOVE "<<move<<" bench="<<bench<<std::endl;
            m.play(move==pool.back()?4:0,1);
            for(int s:{0,1})std::cerr<<"P"<<s<<" "<<m.front(s).at("skills")<<std::endl;
            check("出场精灵",m.front(0).at("id")==id);
        }
    }
}
}
