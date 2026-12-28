#pragma once
#include "pets_a_actions.h"
#include <fstream>
namespace swarm66 {
using namespace pets_a;
constexpr int pass=-2;
inline const std::map<int,std::array<int,5>> bars{
 {4618,{37199,28648,28649,37202,37203}},{4377,{35911,27982,27983,35915,35916}},
 {4387,{35946,27999,28000,35950,35951}},{4972,{38665,29530,29531,38666,38667}},
 {12,{10008,20016,20017,10039,10036}}};
inline ElfPet pet(int id,int move=0,bool soul=true,std::vector<int> disable={},int speed=400,int hp=3000){
    BattlePetMessage a;
    a.pet_id=id; a.chosen_skills_id=bars.at(id);
    if(move) a.chosen_skills_id[0]=move;
    a.numerical_base={120,120,100,100,speed,hp};
    if(!soul)a.disabled_effects.soul_marks={2216,1964,1970,2576};
    a.disabled_effects.skill_effects=disable;
    return PetFactory::create_pet(a);
}
inline ElfPet foe(int hp=6000,int speed=100,int attack=100){
    return make_pet(2,"对照",{10004,20017,20050,16131,20027},speed,attack,hp);
}
struct Duel:Match {
    using Match::Match;
    int pp(int s,int i){return front(s).at("skills").at(i).at("pp");}
    bool mark(int s,const std::string& name){
        auto x=front(s).at("marks");
        return std::ranges::any_of(x,[&](const Json& k){return k.at("name")==name;});
    }
    void show(){
        for(int s:{0,1}){
            auto p=front(s);
            std::cerr<<" #"<<p["id"]<<" hp "<<p["hp"]<<" shield "<<p["shield"]<<"/"<<p["cover"]
              <<" levels "<<p["levels"]<<" states "<<p["abnormalStates"]<<" marks "<<p["marks"]<<" pp";
            for(auto& k:p["skills"])std::cerr<<" "<<k["pp"];
        }
        if(dump().find("\"preemptiveRight\":\"player")!=std::string::npos)std::cerr<<" first "<<first();
        std::cerr<<"\n";
    }
    void check(const char* tag,bool yes){
        failures+=!yes;std::cerr<<(yes?"OK ":"FAIL ")<<tag;show();
    }
};
inline Team bench(ElfPet p){auto a=lineup(p);std::swap(a[0],a[1]);return a;}
}
