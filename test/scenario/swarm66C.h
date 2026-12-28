#pragma once
#include "add04_pairs.h"
namespace swarm66 {
using namespace add04;
constexpr Bar sp={29503,38625,29502,38624,38626}, lei={37906,29043,29044,37907,37908},
 gaia={38539,29457,29458,38540,38541}, fo={19281,24736,24737,19285,19286};
inline int pp(Match& m,int side,int slot){return m.front(side).at("skills").at(slot).at("pp");}
inline int type(Match& m,int s){
 const auto components=m.front(s).at("elementalAttributes");
 int a=components.at(0),b=components.at(1);
 if(!b)return a;
 for(const auto& t:official_data::OfficialDataStore::instance().repository().type_components())
   if(t.second==std::make_pair(a,b))return t.first;
 throw std::runtime_error("unmapped type pair "+components.dump());
}
inline ElfPet resistPercent(ElfPet p){
 p.damage_resist={0,35,35};return p;
}
inline ElfPet spent(ElfPet p){
 for(auto& sk:p.skills)sk.pp=1;
 return p;
}
inline Team entered(ElfPet p,bool second){
 auto a=lineup(p); if(second)std::swap(a[0],a[1]);return a;
}
inline ElfPet atHp(ElfPet p,int hp){p.hp=hp;return p;}
inline void all(Match& m,int s,int id,int n){
 for(int i=0;i<6;i++)eq(id,false,"level "+std::to_string(i),n,m.level(s,i));
}
}
