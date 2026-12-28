#pragma once
#include "add01_match.h"
#include <primitives/battle_primitives.h>
namespace a66 {
using namespace add01;
using Bar=std::array<int,5>;
constexpr Bar water{37383,28738,10020,37387,37381}, fire{37388,28740,28741,37392,37382},
    grass{37375,28734,28735,37379,37380}, ice{38522,29444,29445,38523,38524},
    bird{10001,20017,10008,10037,10036}, monkey{10006,20014,10028,10034,20004},
    turtle{10004,20010,10024,10025,20002}, plant{10001,20001,10003,20009,20008};
inline ElfPet pet(int id,Bar skills,int hp=6000,int speed=450,int atk=240,int off=0,int trait=0){
    BattlePetMessage q;q.pet_id=id;q.chosen_skills_id=skills;q.common_trait_id=trait;
    q.numerical_base={atk,atk/2,200,200,speed,hp};
    if(id==4647||id==4942)std::swap(q.numerical_base[0],q.numerical_base[1]);
    if(off>=10000)q.disabled_effects.soul_marks={off-10000};
    else if(off)q.disabled_effects.skill_effects={off};
    return PetFactory::create_pet(q);
}
inline ElfPet target(int id=12,int hp=18000,int speed=200,int atk=300){
    return pet(id,id==9?monkey:id==3?plant:id==6?turtle:bird,hp,speed,atk);
}
inline Team team(ElfPet a,ElfPet b,bool bench=false){
    Team t=make_party(PetFactory::create_empty_pet());t[bench]=a;t[!bench]=b;return t;
}
struct Fight:Match{
    Fight(Team a,Team b,int seed=817):Match(a,b,seed){ctx().enable_tape(true);}
    Fight(ElfPet a,ElfPet b,bool bench=false,int seed=817):
        Fight(team(a,target(6),bench),team(b,target(3)),seed){if(bench)go(11);}
    int pp(int s,int i){return front(s).at("skills").at(i).at("pp");}
    int shield(int s){return front(s).at("shield");}
    int cover(int s){return front(s).at("cover");}
    int damage(int s,DamageKind k){
        int n=0;for(auto& p:ctx().tape_.samples())for(auto& e:p.events)
            if(e.type==EventType::EVENT_TAKE_DAMAGE&&e.target==s&&e.damage_kind==int(k))n+=e.amount;
        return n;
    }
    int red(int s=1){return damage(s,DamageKind::NORMAL);}
    int pct(int s=1){return damage(s,DamageKind::PERCENT_VALUE)+damage(s,DamageKind::PERCENT);}
    int fixed(int s=1){return damage(s,DamageKind::FIXED);}
    bool crit(){return dump().find("\"critHappened\":[true,")!=std::string::npos;}
    void go(int a=pass,int b=pass){
        ctx().tape_.clear_delivered();play(a,b);
        std::cerr<<"panel first="<<first()<<" crit0="<<crit();
        for(int s:{0,1}){
            auto p=front(s);std::cerr<<" side="<<s<<" cover="<<p.at("cover")<<" pp=";
            for(auto& k:p.at("skills"))std::cerr<<k.at("id")<<"/"<<k.at("pp")<<" ";
            std::cerr<<"damage red/pct/fixed/true="<<red(s)<<"/"<<pct(s)<<"/"<<fixed(s)<<"/"<<damage(s,DamageKind::TRUE_DMG);
        }
        std::cerr<<"\n";
    }
};
inline void expect(const char* label,bool yes){check(label,1,yes);}
}
