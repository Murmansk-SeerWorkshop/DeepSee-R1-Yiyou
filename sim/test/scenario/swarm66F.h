#pragma once
#include "add07_duel.h"
namespace swarm66 {
using namespace duel07;
using Bar=std::array<int,5>;
constexpr int pass=-2;
inline ElfPet unit(int id,Bar moves,int speed=500,int attack=180,int hp=6000,bool soul=true) {
    const auto& db=official_data::OfficialDataStore::instance().repository();
    auto mon=db.load_monster(id);
    REQUIRE(mon.has_value());
    SoulMark sm;
    if(soul){
        auto rows=db.load_soul_mark_displays_by_monster(id);
        REQUIRE(!rows.empty());
        auto& r=rows.back();
        sm=SoulMark(r.effect_id,r.come,r.tips_plain,EffectArgs(r.args));
        sm.monster_id=id;
    }
    return make_pet(id,mon->name,moves,speed,attack,hp,sm);
}
inline ElfPet rival(int speed=250,int attack=140,int hp=6000,Bar moves={10004,20017,20011,20023,14022}){
    return unit(2,moves,speed,attack,hp,false);
}
inline Team pairOf(ElfPet first,ElfPet second){
    auto t=solo(first);
    t[1]=second;
    return t;
}
inline void check(int id,const char* label,int want,int got){
    eq(id,false,label,want,got);
}
inline int pp(Match& b,int side,int slot){return pp07(b,side,slot);}
inline int shield(Match& b,int s=0){return b.front(s).at("shield");}
inline int sum(Match& b,int s){return level_sum(b,s);}
inline int mark(Match& b,int s,int id){return marks07(b,s,id);}
inline void all(Match& b,int s,int n,int id){
    for(int j=0;j<6;j++)check(id,"六项能力",n,b.level(s,j));
}
inline ElfPet injured(ElfPet p,int hp){p.hp=hp;return p;}
}
