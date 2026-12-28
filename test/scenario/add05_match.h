#pragma once
#include "mistike_wuxiang_19.h"
namespace add05 {
using namespace souls19;
inline int pp(Match& m,int s,int i){return m.front(s).at("skills").at(i).at("pp");}
inline int zeros(Match& m,int s){
    int n=0;
    for(int i=0;i<5;i++) n+=pp(m,s,i)==0;
    return n;
}
inline void check(std::string label,bool ok){
    std::cerr<<"OBS "<<label<<" "<<(ok?"OK":"FAIL")<<std::endl;
    failures+=!ok;
}
inline ElfPet rival(int speed=300,int atk=100,int hp=6000){
    return make_pet(2,"对手",{10004,20017,14022,20027,28440},speed,atk,hp);
}
inline ElfPet build(int id,int soul,std::array<int,5> moves,int speed=200,int atk=100){
    return make_pet(id,"受测",moves,speed,atk,6000,official_mark(id,soul));
}
}
