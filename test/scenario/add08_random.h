#pragma once
// 从 play 运行，父目录放 builds-all.json、meta_pets.json。
// 6v6 仅提交合法动作，按客户端 skillResolution 确认真正用技，整局比较逐决策可见快照。
#include "scenario_harness.h"
#include "../../src/server/legal_actions.cpp"
#include <entities/pet_factory.h>
#include <nlohmann/json.hpp>
#include <random>
#include <fstream>
#include <set>
using J=nlohmann::json;
using Action=BattleFsm::ActionType;
namespace {
J cfg,pool;
std::map<int,std::vector<int>> moves{
 {3886,{33401,24266,17769,26780,33402,26781,33403,37809,28973,37810}},
 {4633,{37300,28699,37302,28700,37303,28701,37304}},
 {3741,{19311,32670,26429,32671,26430,32672,29246}}};
std::map<int,std::vector<int>> fifth{{3886,{33404,37811}},{4633,{28702}},{3741,{32673}}};
std::map<int,int> used,seen;
bool listed(int id,const char* k){
    const auto& v=pool.at(k);
    return std::find(v.begin(),v.end(),id)!=v.end();
}
struct Draw {
    std::mt19937 gen;
    int pick(int n){REQUIRE(n>0);return std::uniform_int_distribution<int>(0,n-1)(gen);}
    BattlePetMessage build(int id,const J& v,std::string tier){
        BattlePetMessage p;
        p.pet_id=id;
        if(moves.count(id)){
            auto a=moves.at(id);
            std::shuffle(a.begin(),a.end(),gen);
            std::copy_n(a.begin(),4,p.chosen_skills_id.begin());
            p.chosen_skills_id[4]=fifth.at(id).at(pick(fifth.at(id).size()));
            p.oracle_on=id!=4633;
        }else{
            p.chosen_skills_id=v.at("skills").get<std::array<int,5>>();
            p.oracle_on=v.at("oracle");
            p.trust_bar=v.at("trustBar");
        }
        p.common_trait_id=v.at("traitId");
        auto& g=p.cultivate_cfg;
        g.cultivate=true;
        g.ev=v.at("cultivate").at("ev").get<std::array<int,6>>();
        g.nature_id=v.at("cultivate").at("natureId");
        g.inscriptions=v.at("marks").at(tier).get<std::array<int,3>>();
        g.title_id=cfg.at("titles").at(0).at("id");
        auto& r=g.resist;
        r.enabled=true;
        auto& normal=cfg.at("resistance").at("normal");
        r.damage=normal.at("damage").get<std::array<int,3>>();
        std::vector<int> controls;
        for(auto& kv:cfg.at("resistance").at("frequency").items())controls.push_back(std::stoi(kv.key()));
        std::shuffle(controls.begin(),controls.end(),gen);
        for(size_t i=0;i<normal.at("control").size();++i)r.control[i]={controls[i],normal.at("control").at(i).get<int>()};
        r.uncontrol[0]={cfg.at("resistance").at("weak").at(pick(3)).get<int>(),normal.at("uncontrol").at(0).get<int>()};
        r.complete_immunity=5;
        return p;
    }
    SeerRobot team(int focus,std::string tier){
        std::array<BattlePetMessage,6> team{};
        std::set<int> chosen;
        int two=0,three=0;
        auto& pets=cfg.at("pets");
        if(focus){
            std::vector<J> fits;
            for(auto& p:pets)for(auto& v:p.at("variants"))
                if(v.at("cultivate").at("ev").at(focus==4633?1:0)==252&&v.at("cultivate").at("ev").at(4)==252)fits.push_back(v);
            team[0]=build(focus,fits.at(pick(fits.size())),tier);
            chosen.insert(focus);
            three+=listed(focus,"limit3");
        }
        while(chosen.size()<6){
            auto& p=pets.at(pick(pets.size()));
            int id=p.at("id");
            if(chosen.count(id)||listed(id,"ban0")||(two==2&&listed(id,"limit2"))||(three==3&&listed(id,"limit3")))continue;
            auto& vs=p.at("variants");
            team[chosen.size()]=build(id,vs.at(pick(vs.size())),tier);
            chosen.insert(id);two+=listed(id,"limit2");three+=listed(id,"limit3");
        }
        MedicineStock stock;
        for(auto& kv:cfg.at("medicines").items())stock[std::stoi(kv.key())]=kv.value();
        auto eq=cfg.at("suits").at(pick(cfg.at("suits").size())).at("parts").get<std::vector<int>>();
        auto& goggles=cfg.at("goggles");
        auto it=goggles.begin();std::advance(it,pick(goggles.size()));eq.push_back(std::stoi(it.key()));
        return SeerRobotFactory::create_robot(team,stock,eq);
    }
};
std::vector<std::string> play(int seed,bool compare,bool record){
    Draw draw{std::mt19937(seed)};
    int focus=std::array{3886,4633,3741}[seed%3],side=seed%2;
    std::array<SeerRobot,2> robots{draw.team(side?0:focus,"280"),draw.team(side?focus:0,"310")};
    scenario::StubControlBlock control;
    BattleContext c(&control,robots.data(),true,seed);
    c.max_rounds=cfg.at("rounds");c.effect_arg_fail_fast=true;
    BattleFsm f(false);
    f.run(&c);
    std::vector<std::string> trace;
    int pending=0;
    for(int point=0;;++point){
        REQUIRE(point<=400&&!c.effect_arg_faulted);
        if(compare)trace.push_back(c.getStateJson());
        if(pending&&(c.currentState==State::FINISHED||c.currentState==State::CHOOSE_AFTER_DEATH||
            (c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT&&!c.operation_collected[side]))){
            if(record&&!used.count(pending)&&c.getFullStateJson().find("\"player"+std::to_string(side)+"Used\":true")!=std::string::npos){
                ++used[pending];std::cout<<"CAST seed="<<seed<<" side="<<side<<" pet="<<focus<<" skill="<<pending<<std::endl;
            }
            pending=0;
        }
        if(c.currentState==State::FINISHED)break;
        bool death=c.currentState==State::CHOOSE_AFTER_DEATH;
        REQUIRE(death||c.currentState==State::OPERATION_CHOOSE_SKILL_MEDICAMENT);
        int s=death?!server::player_must_switch_pet(c,0):c.operation_collected[0];
        auto legal=server::compute_legal_actions(c,s);
        std::vector<std::pair<Action,int>> opts;
        bool active=false;
        for(auto& p:legal.pets){
            REQUIRE(p.hp<=p.max_hp);
            if(p.on_stage&&p.id==focus)active=true;
            if(p.usable)opts.emplace_back(Action::CHOOSE_PET,p.slot);
        }
        if(active&&record)++seen[focus];
        if(!death){
            if(legal.can_skip)opts.emplace_back(Action::NONE,0);
            for(auto& a:legal.skills){
                REQUIRE(a.pp>=0);
                if(a.usable)opts.emplace_back(Action::SELECT_SKILL,a.index);
            }
            for(auto& a:legal.medicines)if(a.usable)opts.emplace_back(Action::USE_MEDICINE,a.index);
        }
        auto [op,i]=opts.at(draw.pick(opts.size()));
        if(active&&op==Action::SELECT_SKILL)pending=legal.skills.at(i).id;
        int buf[4]={s,int(op),i,0};
        c.m_buffer.assign(reinterpret_cast<char*>(buf),reinterpret_cast<char*>(buf)+sizeof buf);
        c.is_empty=false;f.run(&c);
    }
    return trace;
}
}
