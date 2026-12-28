#pragma once
#include "pets_a_actions.h"
namespace add13 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet foe(int speed=180,int hp=12000,int atk=180) {
    return make_pet(2,"对方",{10004,20017,20050,20023,20027},speed,atk,hp);
}
inline ElfPet host(int p,int soul,std::array<int,5> moves,int speed=320,int hp=6000,int atk=180){
    return make_pet(p,"本人",moves,speed,atk,hp,official_mark(p,soul));
}
struct Duel : Match {
    Duel(ElfPet p, ElfPet q, bool bench=false,int seed=807313):
        Match(bench?back(p):lineup(p),lineup(q),seed) {if(bench) turn(11,pass);}
    static Team back(ElfPet p){auto t=lineup(p);std::swap(t[0],t[1]);return t;}
    int pp(int side,int i){return front(side).at("skills").at(i).at("pp");}
    int sum(int side){int v=0;for(int i=0;i<5;++i)v+=pp(side,i);return v;}
    int mark(int side,int id){
        auto p=front(side);
        for(auto& m:p.at("marks"))if(m.at("id")==id)return m.at("count");
        return -1;
    }
    void turn(int a=pass,int b=pass){
        play(a,b);
        for(int s=0;s<2;++s){
            auto p=front(s);
            std::cerr<<"panel "<<s<<" cover="<<p.at("cover")<<" marks="<<p.at("marks")<<" pp=";
            for(auto& k:p.at("skills"))std::cerr<<k.at("id")<<":"<<k.at("pp")<<" ";
        }
        std::cerr<<"first="<<first()<<"\n";
    }
};
inline void expect(const char* name,bool ok){
    std::cerr<<"OBS "<<name<<(ok?" OK":" FAIL")<<std::endl;
    CHECK(ok,name);
}
}
