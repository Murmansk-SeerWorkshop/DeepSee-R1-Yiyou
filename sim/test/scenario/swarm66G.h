#pragma once
#include "add02_paths.h"
#include <set>
namespace g66 {
using namespace add02;
using Bar=std::array<int,5>;
constexpr Bar bird{36842,28435,28436,36846,36847}, sun{36141,28090,28091,36146,36147},
              rock{38533,29453,29454,38534,38535}, steel{38507,29435,29436,38508,38509};
constexpr Bar probes{10004,20017,10630,22240,21749};
inline ElfPet host(int id, Bar bar, bool soul=true,int speed=500,int hp=6000,std::vector<int> off={}) {
    BattlePetMessage b;
    b.pet_id=id;b.chosen_skills_id=bar;
    if(!soul)b.disabled_effects.soul_marks={2157,2025,1383,2543};
    b.disabled_effects.skill_effects=off;
    b.numerical_base={300,300,300,300,speed,hp};
    return PetFactory::create_pet(b);
}
inline ElfPet target(int spd=120,Bar bar=probes,int hp=12000){
    return make_pet(2,"对手",bar,spd,200,hp);
}
struct Fight:Match{
    using Match::Match;
    void turn(int a,int b=pass){
        ctx().enable_tape(true);trace_turn(*this,a,b);
    }
    int count(EventType type,int side,int amount=-1){
        int n=0;
        for(const auto& f:ctx().tape_.samples())for(const auto& e:f.events)
            if(e.type==type && e.target==side && (amount<0||e.amount==amount))++n;
        return n;
    }
    int damage(int side,int kind=0){
        int n=0;
        for(const auto& f:ctx().tape_.samples())for(const auto& e:f.events)
            if(e.type==EventType::EVENT_TAKE_DAMAGE&&e.target==side&&e.damage_kind==kind)n+=e.amount;
        return n;
    }
    int pink(int s){return damage(s,2)+damage(s,3);}
    int left(int s,int id){
        auto a=front(s).at("abnormalStates");
        for(auto& x:a)if(x.at("id")==id)return x.at("remaining");
        return 0;
    }
    int zero(int s){int n=0;for(int i=0;i<5;i++)n+=pp(*this,s,i)==0;return n;}
    int shield(int s){return front(s).at("shield");}
    void all(int s,int value){for(int i=0;i<6;i++)REQUIRE(level(s,i)==value);}
};
inline int errors=0;
inline void check(bool test,const std::string& label){
    std::cerr<<(test?"OK ":"FAIL ")<<label<<std::endl;
    errors+=!test;
}
}
