#pragma once
#include "add13_play.h"
namespace add13 {
inline ElfPet without(ElfPet p,int slot,int id){
    auto mon=official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    if(!mon)throw std::runtime_error("No official monster "+std::to_string(p.id));
    auto& k=p.skills.at(slot);
    DisabledEffects de;
    de.skill_effects.push_back(id);
    const int before=k.pp;
    k=Skills(k.id,*mon,{},de);
    k.pp=before;
    k.critical_strike_rate=0;
    return p;
}
inline std::string panel(Duel& m){
    std::ostringstream v;
    v<<m.first();
    for(int side:{0,1}){
        auto s=m.front(side);
        v<<" "<<s.at("hp")<<" "<<s.at("levels")<<" "<<s.at("shield")<<" "<<s.at("cover")<<" ";
        for(auto& k:s.at("skills"))v<<k.at("pp")<<",";
        v<<" "<<s.at("abnormalStates")<<" "<<s.at("marks");
    }
    return v.str();
}
}
