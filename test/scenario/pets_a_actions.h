#pragma once
#include "scenario_harness.h"
#include <entities/pet_factory.h>
#include <nlohmann/json.hpp>
#include <iostream>

namespace pets_a {
using namespace scenario;
using Team = std::array<ElfPet,6>;
using Action = BattleFsm::ActionType;
using Json = nlohmann::json;
inline Team lineup(ElfPet p) {
    auto team = make_party(PetFactory::create_empty_pet());
    team[0] = std::move(p);
    for (int i : {1,2}) team[i] = make_pet(i+2,"接替",{20017,10004,10630,22240,11668},180,240,30000);
    return team;
}
struct Match : ScenarioBattle {
    Match(Team a, Team b, int seed=807313) : ScenarioBattle(a,b,{},{},{},true) {
        ctx().seed_rng(seed);
        start();
    }
    Match(ElfPet a, ElfPet b, int seed=807313) : Match(lineup(a),lineup(b),seed) {}
    Json front(int side) {
        // 只读 fullstate 中两队的客户端面板。部分魂印的尾部调试数组不符合 JSON。
        auto raw=dump();
        auto begin=raw.find(side?"\"player1\":{\"onStage\"":"\"player0\":{\"onStage\"");
        auto end=raw.find(side?",\"workspace\":":",\"player1\":{",begin);
        REQUIRE(begin!=std::string::npos && end!=std::string::npos);
        auto p=Json::parse(raw.substr(raw.find('{',begin),end-raw.find('{',begin)));
        return p.at("party").at(p.at("onStage").get<int>());
    }
    bool status(int side,int id=-1) {
        const auto states=front(side).at("abnormalStates");
        for(auto& s:states) if(id<0 || s.at("id")==id) return true;
        return false;
    }
    int first() {
        auto raw=dump();
        auto pos=raw.find("\"preemptiveRight\":\"player");
        REQUIRE(pos!=std::string::npos);
        return raw.at(pos+std::string("\"preemptiveRight\":\"player").size())-'0';
    }
    int hp(int side) { return front(side).at("hp"); }
    int level(int side,int index=4) { return front(side).at("levels").at(index); }
    // 0..4 技能槽，10..12 换上对应槽，-1 本侧无需补位，-2 正式空过。
    void play(int a,int b) {
        REQUIRE(state()!=State::FINISHED);
        for (int side : {0,1}) {
            int i=side?b:a;
            if (i==-1) continue;
            if (i==-2) { submit_operation(side,Action::NONE,0); continue; }
            submit_operation(side,i>=10?Action::CHOOSE_PET:Action::SELECT_SKILL,i>=10?i-10:i);
        }
        drive();
        std::cerr<<"ACT "<<a<<"/"<<b;
        for (int side : {0,1}) {
            auto p=front(side);
            std::cerr<<" P"<<side<<" #"<<p.at("id")<<" hp="<<p.at("hp")<<" levels="<<p.at("levels")
                     <<" shield="<<p.at("shield")<<" states="<<p.at("abnormalStates");
        }
        std::cerr<<std::endl;
    }
};
inline SoulMark official_mark(int pet,int id) {
    auto rows=official_data::OfficialDataStore::instance().repository().load_soul_mark_displays_by_monster(pet);
    for(auto& r:rows) if(r.effect_id==id) {
        SoulMark mark(id,r.come,r.tips_plain,EffectArgs(r.args));
        mark.monster_id=pet;
        return mark;
    }
    throw std::runtime_error("missing soul mark");
}
inline int failures=0;
inline void result(int id, bool second, const std::string& want, const std::string& got) {
    std::cerr<<"OBS "<<id<<(second?" second":" first")<<" expected="<<want<<" actual="<<got
             <<(want==got?" OK":" FAIL")<<std::endl;
    failures+=want!=got;
}
}
