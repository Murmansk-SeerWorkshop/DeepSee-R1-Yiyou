#pragma once
#include "mistike_wuxiang_19.h"
namespace add08 {
using namespace souls19;
using Kit=std::array<int,5>;
inline ElfPet pet(int id,int soul,Kit kit,int speed=500,int atk=160,int hp=6000){
    return make_pet(id,"实战",kit,speed,atk,hp,official_mark(id,soul));
}
inline ElfPet rival(int speed=200,int atk=130,int hp=30000){
    return make_pet(2,"对手",{10004,20017,14022,26781,33401},speed,atk,hp);
}
inline int pp(Match& m,int s,int i){return m.front(s).at("skills").at(i).at("pp");}
inline int marks(Match& m,int s,int id){
    auto list=m.front(s).at("marks");
    for(auto& a:list)if(a.at("id")==id)return a.at("count");
    return 0;
}
inline void check(int id,std::string name,bool pass){
    eq(id,false,name,1,pass);
}
inline void cast(Match& m,int i,int j=kPass){
    int before=pp(m,0,i);
    m.play(i,j);
    std::cerr<<"PP "<<i<<" "<<before<<" -> "<<pp(m,0,i)<<" first="<<m.first()<<"\n";
    check(10800,"技能已使用",pp(m,0,i)<before);
}
}
