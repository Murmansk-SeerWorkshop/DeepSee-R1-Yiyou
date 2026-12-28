#pragma once
#include "pets_a_actions.h"

// 直接走正式配招校验、双方提交与客户端面板。指定对战面板使连续出招不致死。
namespace audit17 {
using namespace pets_a;
inline ElfPet fighter(int id, std::array<int,5> bar, int speed=400) {
    BattlePetMessage m;
    m.pet_id=id;
    m.oracle_on=true;
    m.chosen_skills_id=bar;
    m.numerical_base={300,300,350,350,speed,8000};
    return PetFactory::create_pet(m);
}
inline ElfPet dudu(int speed=200) {
    return fighter(256,{20521,10001,20304,20015,10695},speed);
}
inline ElfPet ape() { return fighter(9,{20004,20014,10006,10007,10028}); }
inline void levels(Match& g,int side,int id,const char* expected) {
    result(id,side,expected,g.front(side).at("levels").dump());
}
}

namespace audit17 {
inline ElfPet trained() {
    BattlePetMessage m;
    m.pet_id=41;
    m.chosen_skills_id={20051,10007,10008,10083,10096};
    m.cultivate_cfg.cultivate=true;
    return PetFactory::create_pet(m);
}
inline Json member(Match& g,int side,int slot) {
    auto raw=g.dump();
    auto begin=raw.find(side?"\"player1\":{\"onStage\"":"\"player0\":{\"onStage\"");
    auto end=raw.find(side?",\"workspace\":":",\"player1\":{",begin);
    REQUIRE(begin!=std::string::npos && end!=std::string::npos);
    auto team=Json::parse(raw.substr(raw.find('{',begin),end-raw.find('{',begin)));
    return team.at("party").at(slot);
}
}
