#pragma once
#include "pets_a_actions.h"
namespace add01 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet host(int id, std::array<int,5> bar, int hp=3000,int speed=500,int atk=150) {
    BattlePetMessage msg;
    msg.pet_id=id;
    msg.oracle_on=true; // 最高配置，神谕普通技能和隐藏第五招分别入栏。
    msg.chosen_skills_id=bar;
    msg.numerical_base={atk,atk,200,200,speed,hp};
    return PetFactory::create_pet(msg);
}
inline ElfPet foe(int hp=6000,int speed=200,int atk=150) {
    return make_pet(2,"对照",{10004,20017,14022,20027,37526},speed,atk,hp);
}
inline Team order(ElfPet pet,bool bench) {
    Team t=lineup(pet);
    if(bench) std::swap(t[0],t[1]);
    return t;
}
struct Duel:Match {
    Duel(ElfPet p,bool bench=false,ElfPet q=foe(),int seed=807313)
        : Match(order(p,bench),lineup(q),seed) { if(bench) play(11,pass); }
    Json elements(int s){
        auto raw=dump();
        auto start=raw.find("\"petElementView\":");
        REQUIRE(start!=std::string::npos);
        auto left=raw.find('{',start);
        return Json::parse(raw.substr(left,raw.find('}',left)-left+1)).at(s?"player1":"player0");
    }
    int pp(int s,int k) { return front(s).at("skills").at(k).at("pp"); }
    int cap(int s){return front(s).at("maxHp");}
    void turn(int a,int b=pass) {
        play(a,b);
        for(int s:{0,1}) {
            auto p=front(s);
            std::cerr<<"OBS side="<<s<<" cap="<<cap(s)<<" element="<<elements(s)<<" PP";
            for(auto& skill:p.at("skills")) std::cerr<<" "<<skill.at("pp");
            std::cerr<<"\n";
        }
    }
};
inline void check(const char* label,int want,int got) {
    std::cerr<<"CHECK "<<label<<" want="<<want<<" got="<<got<<(want==got?" OK":" FAIL")<<std::endl;
    failures+=want!=got;
}
inline int done(){return failures?1:0;}
}
