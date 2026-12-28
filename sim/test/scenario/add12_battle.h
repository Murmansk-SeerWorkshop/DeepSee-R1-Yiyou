#pragma once
// 用法：在 play 下运行，父目录放 builds-all.json 与 meta_pets.json 原件。
// 从服务器合法动作随机取样。只把客户端事件流里用出的招式计入覆盖。
#include "scenario_harness.h"
#include "../../src/server/legal_actions.cpp"
#include <entities/pet_factory.h>
#include <nlohmann/json.hpp>
#include <fstream>
#ifdef __linux__
#include <execinfo.h>
#endif
#include <random>
#include <set>
#include <map>
using J=nlohmann::json;
using A=BattleFsm::ActionType;
namespace {
struct Pool {int id,offense;std::vector<int> normal,fifth;};
const Pool group[]={
    {3623,0,{32097,26158,26159,32101,26157,32099,32100,37461,37462,37463},{32102,37464}},
    {3705,1,{32488,26346,26347,32490,13203,32489,28496,28497,36943},{32491,36944}},
    {3724,0,{32587,26390,26391,32589,14816,32588,28380,28381,36744},{32590,36745}},
    {3740,1,{32666,26427,26428,32668,24890,19579,32667,28972,37806,37807},{32669,37808}},
    {3763,1,{32785,26486,26487,32789,26485,32787,32788,29020},{32790,37141}},
    {3932,1,{33648,26899,26900,33652,26898,33650,33651,29093},{33653}},
};
std::map<int,int> casts,entered;
J catalog,bp;
std::vector<BattlePetMessage> choices;
bool has(const char* key,int id){
    auto& list=bp.at(key);
    return std::find(list.begin(),list.end(),J(id))!=list.end();
}
BattlePetMessage from_json(const J& v,const char* grade){
    BattlePetMessage b;
    b.pet_id=v.at("petId");
    b.oracle_on=v.at("oracle");
    b.chosen_skills_id=v.at("skills").get<std::array<int,5>>();
    b.common_trait_id=v.at("traitId");
    auto& x=b.cultivate_cfg;
    x.cultivate=true;
    x.ev=v.at("cultivate").at("ev").get<std::array<int,6>>();
    x.nature_id=v.at("cultivate").at("natureId");
    x.inscriptions=v.at("marks").at(grade).get<std::array<int,3>>();
    x.title_id=catalog.at("titles").at(0).at("id");
    return b;
}
using Team=std::array<BattlePetMessage,6>;
Team draw(std::mt19937& r,int side){
    auto pool=group[r()%std::size(group)];
    auto candidates=choices;
    std::shuffle(candidates.begin(),candidates.end(),r);
    Team result{};
    std::set<int> ids;
    int n2=0,n3=0,n=0;
    for(auto b:candidates){
        if(b.cultivate_cfg.ev[pool.offense]!=252||b.cultivate_cfg.ev[4]!=252)continue;
        b.pet_id=pool.id;
        b.oracle_on=true;
        std::shuffle(pool.normal.begin(),pool.normal.end(),r);
        std::copy_n(pool.normal.begin(),4,b.chosen_skills_id.begin());
        b.chosen_skills_id[4]=pool.fifth[r()%pool.fifth.size()];
        result[n++]=b;
        ids.insert(b.pet_id);
        break;
    }
    REQUIRE(n==1);
    for(auto b:candidates){
        int id=b.pet_id;
        if(ids.contains(id)||has("ban0",id))continue;
        bool l2=has("limit2",id),l3=has("limit3",id);
        if((l2&&n2>=2)||(l3&&n3>=3))continue;
        n2+=l2;n3+=l3;ids.insert(id);
        result[n++]=b;
        if(n==6)break;
    }
    REQUIRE(n==6);
    std::shuffle(result.begin(),result.end(),r);
    return result;
}
std::string play(int seed,bool repeat){
    std::mt19937 r(seed);
    std::array<Team,2> teams{draw(r,0),draw(r,1)};
    MedicineStock stock;
    for(auto& [id,count]:catalog.at("medicines").items())stock.emplace(std::stoi(id),count.get<int>());
    auto make=[&](int side){
        auto robot=SeerRobotFactory::create_robot(teams[side],stock);
        auto& suits=catalog.at("suits");
        robot.equip_item_ids=suits.at(r()%suits.size()).at("parts").get<std::vector<int>>();
        return robot;
    };
    std::array<SeerRobot,2> robots{make(0),make(1)};
    scenario::StubControlBlock cb;
    std::vector<BattleEvent> events;
    BattleContext c(&cb,robots.data(),true,seed);
    c.event_center_.set_delivery_sink(&events);
    c.effect_arg_fail_fast=true;
    c.max_rounds=catalog.at("rounds");
    BattleFsm f(false);
    std::string trace;
    f.run(&c);
    for(int steps=0;;++steps){
        REQUIRE(steps<400);
        REQUIRE(!c.effect_arg_faulted);
        if(repeat)trace+=c.getStateJson();
        for(auto& e:events){
            if(e.type==EventType::EVENT_SKILL_USED){
                if(!repeat)++casts[e.skill_id];
                trace+=std::to_string(e.actor)+"/"+std::to_string(e.skill_id)+",";
            }
        }
        events.clear();
        if(c.currentState==State::FINISHED)break;
        int side=0;
        auto legal=server::compute_legal_actions(c,0);
        if(!legal.can_act){side=1;legal=server::compute_legal_actions(c,1);}
        REQUIRE(legal.can_act);
        std::vector<std::pair<A,int>> options;
        if(legal.can_skip)options.emplace_back(A::NONE,-1);
        for(auto& p:legal.pets){
            if(p.on_stage&&!repeat)++entered[p.id];
            if(p.usable)options.emplace_back(A::CHOOSE_PET,p.slot);
        }
        for(auto& m:legal.medicines)if(m.usable)options.emplace_back(A::USE_MEDICINE,m.index);
        for(auto& s:legal.skills)if(s.usable)
            for(int k=0;k<6;++k)options.emplace_back(A::SELECT_SKILL,s.index);
        REQUIRE(!options.empty());
        auto [a,index]=options[r()%options.size()];
        int buf[]={side,static_cast<int>(a),index,0};
        auto bytes=reinterpret_cast<const char*>(buf);
        c.m_buffer.assign(bytes,bytes+sizeof(buf));
        c.is_empty=false;
        f.run(&c);
    }
    return trace;
}
}
