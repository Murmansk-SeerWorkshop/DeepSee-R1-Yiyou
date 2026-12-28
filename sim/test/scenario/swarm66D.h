#pragma once
#include "add15_match.h"
// Official roster and legal skills. Use a fixed stat line for thresholds and
// staged positions. Only public battle panels are used for the verdicts.
namespace swarm66 {
using namespace add15;
using Bar=std::array<int,5>;
constexpr Bar ken{37881,29025,29026,37882,37883}, yu{31502,25861,31505,31506,31507},
              moon{36573,25848,25849,36574,31481}, horse{36535,28278,26266,36536,36537};
inline ElfPet make(int id,Bar bar,bool soul=true,int speed=400,int hp=3000,int atk=100,
                   std::vector<int> off={}){
    BattlePetMessage p;
    p.pet_id=id;p.oracle_on=id==3507||id==3670;p.chosen_skills_id=bar;
    if(!soul)p.disabled_effects.soul_marks={2369,1106,2109,2096};
    p.disabled_effects.skill_effects=std::move(off);
    auto u=PetFactory::create_pet(p);
    for(auto n:{&u.numericalBase,&u.numericalProperties}){
        (*n)[NumericalPropertyIndex::SPEED]=speed;
        (*n)[NumericalPropertyIndex::HP]=hp;
        (*n)[NumericalPropertyIndex::PHYSICAL_ATTACK]=atk;
        (*n)[NumericalPropertyIndex::SPECIAL_ATTACK]=atk;
        (*n)[NumericalPropertyIndex::DEFENSE]=100;
        (*n)[NumericalPropertyIndex::SPECIAL_DEFENSE]=100;
    }
    u.hp=hp;
    return u;
}
inline ElfPet foe(int speed=200,int hp=6000,int type=0,Bar bar={10004,20010,21749,14022,10037},int atk=100){
    auto t=make_pet(2,"对照",bar,speed,atk,hp);
    t.elementalAttributes={type,0};
    return t;
}
inline void all(Duel& m,int s,int value,const std::string& label){
    for(int i=0;i<6;++i)check(label+" slot"+std::to_string(i),value,m.level(s,i));
}
inline void init(){ REQUIRE(PetFactory::initialize_runtime_data()); }
}
