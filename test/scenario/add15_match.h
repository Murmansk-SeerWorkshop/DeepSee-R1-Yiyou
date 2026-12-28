#pragma once
#include "pets_a_actions.h"
namespace add15 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet unit(int id,int mark,int move,int speed=500,int hp=3000,int atk=150){
    return make_pet(id,std::to_string(id),{move,10004,20017,20027,14022},speed,atk,hp,
                    mark?official_mark(id,mark):SoulMark{});
}
inline ElfPet target(int speed=200,int atk=150,int hp=30000){
    return unit(2,0,10004,speed,hp,atk);
}
struct Duel:Match {
    using Match::Match;
    int pp(int side,int slot=0){return front(side)["skills"][slot]["pp"];}
    int shield(int side){return front(side)["shield"];}
    void cast(int move,int other=pass){
        auto before=pp(0);
        std::cerr<<"MOVE "<<move<<" pp="<<before<<std::endl;
        play(0,other);
        std::cerr<<"PP "<<pp(0)<<" first="<<first()<<std::endl;
    }
};
inline Team startTeam(bool bench,ElfPet p){
    auto t=lineup(p);
    if(bench) std::swap(t[0],t[1]);
    return t;
}
inline void check(std::string name,int expected,int got){
    std::cerr<<name<<" expected="<<expected<<" actual="<<got<<(expected==got?" OK":" FAIL")<<std::endl;
    failures+=expected!=got;
}
inline int done(){ REQUIRE(failures==0); return 0; }
}
