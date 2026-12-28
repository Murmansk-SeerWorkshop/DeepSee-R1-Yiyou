#pragma once
#include "pets_a_actions.h"
namespace add18 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet foe(int speed=180,int atk=150) {
    return make_pet(2,"对照",{10004,20017,14022,20027,20455},speed,atk,6000);
}
inline Team side(ElfPet p,bool bench) {
    auto t=lineup(p);
    if(bench) std::swap(t[0],t[1]);
    return t;
}
struct Game:Match {
    Game(ElfPet host,bool bench=false,ElfPet opponent=foe(),int seed=807313)
      :Match(side(host,bench),lineup(opponent),seed) {
        if(bench) play(11,pass);
    }
    int pp(int s,int i){return front(s).at("skills").at(i).at("pp");}
    void check(int id,int expected,int actual){
        result(id,false,std::to_string(expected),std::to_string(actual));
    }
    void all(int id,int s,int n){for(int i=0;i<6;++i)check(id,n,level(s,i));}
};
}
