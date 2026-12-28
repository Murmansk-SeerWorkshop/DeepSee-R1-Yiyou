#pragma once
#include "scenario_harness.h"
#include "../../src/server/legal_actions.cpp"
#include <entities/pet_factory.h>
#include <nlohmann/json.hpp>
#include <random>
#include <fstream>
#include <map>
#include <set>
namespace {
using J=nlohmann::json;
using A=BattleFsm::ActionType;
using Set=std::set<int>;
J pool;
std::map<int,Set> wanted;
std::map<std::pair<int,int>,int> casts;
std::map<int,int> starts;
std::mt19937 rng;
// 将越界原件保留到汇总再断言，避免一个坏局阻止后续种子执行。
std::map<int,server::LegalPet> overflow;
int pick(int n){REQUIRE(n>0);return std::uniform_int_distribution<int>(0,n-1)(rng);}
const J& one(const J& a){return a.at(pick(a.size()));}
bool has(const J& a,int id){return std::find(a.begin(),a.end(),id)!=a.end();}
BattlePetMessage build(const J& v,const std::string& tier){
    BattlePetMessage p;
    p.pet_id=v.at("petId");
    p.oracle_on=v.at("oracle");
    if(v.contains("normal")){
        auto moves=v.at("normal").get<std::vector<int>>();
        std::shuffle(moves.begin(),moves.end(),rng);
        for(int i=0;i<4;++i){
            p.chosen_skills_id[i]=moves.at(i);
            p.trust_bar|=has(v.at("extra"),moves[i]);
        }
        p.chosen_skills_id[4]=one(v.at("fifth"));
    }else{
        p.chosen_skills_id=v.at("skills").get<std::array<int,5>>();
        p.trust_bar=v.at("trustBar");
    }
    auto& c=p.cultivate_cfg;
    c.cultivate=true;
    const auto& z=v.at("cultivate");
    c.ev=z.at("ev").get<std::array<int,6>>();
    c.nature_id=z.at("natureId");
    c.inscriptions=v.at("marks").at(tier).get<std::array<int,3>>();
    c.hp_cap20=z.at("hpCap20");c.guild_boost=z.at("guild");c.annual_bonus=z.at("annual");
    c.title_id=one(pool.at("titles")).at("id");
    p.common_trait_id=v.at("traitId");
    auto& r=c.resist;
    r.enabled=true;
    auto& profile=pool.at("resistance");
    auto& res=profile.at(std::bernoulli_distribution(profile.at("highProbability").get<double>())(rng)?"high":"normal");
    r.damage=res.at("damage").get<std::array<int,3>>();
    r.complete_immunity=profile.at("completeImmunity");
    std::vector<int> controls;
    for(auto it=profile["frequency"].begin();it!=profile["frequency"].end();++it)controls.push_back(std::stoi(it.key()));
    std::shuffle(controls.begin(),controls.end(),rng);
    for(size_t i=0;i<res["control"].size();i++)r.control.at(i)={controls.at(i),res["control"][i].get<int>()};
    for(size_t i=0;i<res["uncontrol"].size();i++)r.uncontrol.at(i)={profile["weak"][i].get<int>(),res["uncontrol"][i].get<int>()};
    return p;
}
SeerRobot team(int target,const std::string& tier){
    std::array<BattlePetMessage,6> party;
    Set ids;
    auto& bp=pool.at("bp");
    int n2=0,n3=0;
    for(int i=0;i<6;){
        auto& v=(i==0&&target>=0)?pool.at("add03").at(target):one(one(pool.at("pets")).at("variants"));
        int id=v.at("petId");
        bool two=has(bp.at("limit2"),id),three=has(bp.at("limit3"),id);
        if(has(bp.at("ban0"),id)||ids.count(id)||(two&&n2>=2)||(three&&n3>=3))continue;
        ids.insert(id);n2+=two;n3+=three;
        party[i++]=build(v,tier);
    }
    REQUIRE(ids.size()==6&&n2<=2&&n3<=3);
    auto parts=one(pool.at("suits")).at("parts").get<std::vector<int>>();
    auto& glasses=pool.at("goggles");
    auto it=glasses.begin();std::advance(it,pick(glasses.size()));
    parts.push_back(std::stoi(it.key()));
    MedicineStock stock;
    for(auto& [id,n]:pool.at("medicines").items())stock.emplace(std::stoi(id),n.get<int>());
    return SeerRobotFactory::create_robot(party,stock,parts);
}
std::vector<std::string> play(int seed,bool record){
    rng.seed(seed);
    int side=pick(2),target=pick(pool.at("add03").size());
    int roll=pick(100);
    std::string a=roll<45?"280":roll<62?"310":roll<79?"280":roll<92?"260":"low";
    std::string b=roll<62?"310":roll<79?"280":pick(2)?"310":"280";
    if(pick(2))std::swap(a,b);
    std::array<SeerRobot,2> teams{team(side==0?target:-1,a),team(side==1?target:-1,b)};
    scenario::StubControlBlock cb;
    BattleContext c(&cb,teams.data(),true,seed);
    c.effect_arg_fail_fast=true;
    c.max_rounds=pool.at("rounds");
    BattleFsm f(false);
    std::vector<BattleEvent> events;
    c.event_center_.set_delivery_sink(&events);
    f.run(&c);
    std::vector<std::string> states;
    int id=pool["add03"][target]["petId"];
    for(int step=0;;++step){
        REQUIRE(step<400);
        if(!record && seed>100){
            std::cerr<<"REPLAY seed="<<seed<<" step="<<step<<" state="<<c.getStateJson()<<"\n";
        }
        if(seed<=100){
            std::string state=c.getStateJson();
            states.push_back(state.substr(state.find("\"round\"")));
        }
        if(c.currentState==State::FINISHED)break;
        int s=c.currentState==State::CHOOSE_AFTER_DEATH?(server::player_must_switch_pet(c,0)?0:1):
              (c.operation_collected[0]?1:0);
        auto legal=server::compute_legal_actions(c,s);
        std::vector<std::pair<A,int>> options;

        for(auto& p:legal.pets){
            if(p.hp>p.max_hp&&overflow.emplace(seed,p).second)std::cerr<<"OVERFLOW seed="<<seed<<" step="<<step<<" pet="<<p.id
                <<" hp="<<p.hp<<" max="<<p.max_hp<<" state="<<c.getStateJson()<<std::endl;
            if(!overflow.count(seed))REQUIRE(p.hp<=p.max_hp);
            if(!p.on_stage&&p.usable)options.emplace_back(A::CHOOSE_PET,p.slot);
        }
        if(step==0&&record){
            auto roster=server::compute_legal_actions(c,side);
            for(auto& p:roster.pets)if(p.on_stage&&p.id==id)++starts[id];
        }
        if(!legal.must_choose_pet){
            if(legal.can_skip)options.emplace_back(A::NONE,0);
            for(auto& m:legal.medicines)if(m.usable)options.emplace_back(A::USE_MEDICINE,m.index);
            for(auto& k:legal.skills){
                REQUIRE(k.pp>=-1);
                if(k.usable)for(int j=0;j<6;++j)options.emplace_back(A::SELECT_SKILL,k.index);
            }
        }
        auto [action,index]=options.at(pick(options.size()));
        if(!record && seed>100)
            std::cerr<<"INPUT side="<<s<<" action="<<int(action)<<" index="<<index<<"\n";
        int buf[]={s,int(action),index,0};
        c.m_buffer.assign(reinterpret_cast<const char*>(buf),reinterpret_cast<const char*>(buf)+sizeof(buf));c.is_empty=false;
        events.clear();
        f.run(&c);
        for(auto& ev:events)if(ev.type==EventType::EVENT_SKILL_USED){
            if(seed<=100)states.push_back(std::to_string(ev.actor)+"/"+std::to_string(ev.skill_id));
            if(record&&ev.actor==side&&wanted.at(id).count(ev.skill_id))++casts[{id,ev.skill_id}];
        }
    }
    return states;
}
}
