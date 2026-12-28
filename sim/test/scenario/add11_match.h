#pragma once
#include "mistike_wuxiang_19.h"
namespace add11 {
using namespace souls19;
inline const std::map<int,std::vector<int>> pools={
{3407,{30950,25584,25585,30954,25583,30952,30953,38407,29361,38408,30955,38409}},
{3430,{31080,25649,25650,31084,25648,31082,31083,29448,31085}},
{3467,{31268,25744,25745,31272,25743,31270,31271,31273}},
{3488,{31388,25803,25804,31390,30620,31389,29402,31391,38462,38463}},
{3613,{32042,26130,26131,32044,30517,32043,28646,37193,37194,32045,37195}}};

inline ElfPet build(int id,std::array<int,5> moves,int omit=0,int noMark=0) {
    BattlePetMessage msg;
    msg.pet_id=id;
    if(omit)msg.disabled_effects.skill_effects.push_back(omit);
    if(noMark)msg.disabled_effects.soul_marks.push_back(noMark);
    msg.oracle_on=true;
    // builds-all 4622 (physical HP) and 5000 (special speed) 280-point templates.
    auto& cfg=msg.cultivate_cfg;
    cfg.cultivate=true;
    if(id==3430||id==3613){
        cfg.ev={0,252,0,0,252,6};
        cfg.nature_id=16;
        cfg.inscriptions={42693,42692,42695};
    }else{
        cfg.ev={252,0,0,6,0,252};
        cfg.nature_id=1;
        cfg.inscriptions={42694,42742,42691};
    }
    msg.chosen_skills_id=moves;
    return PetFactory::create_pet(msg);
}
inline int pp(Match& m,int s,int i) {return m.front(s)["skills"][i]["pp"];}
inline bool fifth(int move){
    switch(move){
    case 30955:case 38409:case 31085:case 31273:case 31391:case 32045:case 37195:return true;
    default:return false;
    }
}
inline std::array<int,5> loadout(const std::vector<int>& pool,int i){
    std::array<int,5> bar{};
    int n=0;
    for(int j=0;j<int(pool.size());++j){
        int k=pool[(i+j)%pool.size()];
        if(fifth(k)){if(!bar[4])bar[4]=k;}
        else if(n<4)bar[n++]=k;
    }
    REQUIRE(n==4 && bar[4]);
    return bar;
}
inline void exercise(int id,std::vector<int> pool) {
    for(int i=0;i<int(pool.size());++i) {
        auto bar=loadout(pool,i);
        int slot=fifth(pool[i])?4:0;
        for(bool slow:{false,true}) {
            auto foe=plain(2,slow?800:1,50,1500);
            std::vector<BattleEvent> events;
            Match m(build(id,bar),foe);
            m.ctx().event_center_.set_delivery_sink(&events);
            int before=pp(m,0,slot);
            std::cerr<<"MOVE "<<id<<" "<<bar[slot]<<" slow="<<slow<<" pp="<<before<<"\n";
            m.play(slot,1);
            std::cerr<<"AFTER pp="<<pp(m,0,slot)<<" first="<<m.first()<<"\n";
            bool seen=false;
            for(const auto& ev:events){
                if(ev.type==EventType::EVENT_SKILL_USED && ev.actor==0){
                    std::cerr<<"USED "<<ev.skill_id<<"\n";
                    seen|=ev.skill_id==bar[slot];
                }
                if(ev.type==EventType::EVENT_TAKE_DAMAGE)
                    std::cerr<<"DAMAGE "<<ev.actor<<" -> "<<ev.target<<" type="<<ev.damage_kind<<" amount="<<ev.amount<<"\n";
                if(ev.type==EventType::EVENT_HEAL_RESTORED)
                    std::cerr<<"HEAL "<<ev.target<<" amount="<<ev.amount<<"\n";
            }
            REQUIRE(before>0);
            REQUIRE(seen);
        }
    }
}
struct Entry:Match {
    Entry(bool bench,ElfPet pet,ElfPet other):Match(bench?team(plain(3),pet):team(pet,plain(3)),lineup(other)){
        if(bench) play(11,kPass);
    }
};
}
