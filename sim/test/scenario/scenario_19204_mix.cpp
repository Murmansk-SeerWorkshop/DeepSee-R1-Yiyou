// 沿用 12099 的客户端重放。用外部配置运行 3000场，前100场逐帧重放。只统计客户端事件带的实际用招。
#include "pets_a_actions.h"
#include "../../src/server/legal_actions.cpp"
#include <fstream>
#include <random>
#include <set>
using namespace pets_a;
namespace {
Json catalog;
std::map<std::pair<int,int>,int> hits;
std::map<int,int> seen;
const std::map<int,std::array<int,3>> extra{
    {4600,{28585,37091,37092}}, {4503,{28298,36576,36577}}};
std::vector<StateSample> game(unsigned seed,bool record,bool replay){
    std::mt19937 gen(seed);
    auto pick=[&](const auto& a)->const auto&{return a.at(gen()%a.size());};
    auto side=[&](bool mine){
        Team team=make_party(PetFactory::create_empty_pet());
        auto candidates=catalog.at("pets");
        std::shuffle(candidates.begin(),candidates.end(),gen);
        // 实战组和高级池组同局，双方均带这对组合，队友均取自 builds-all。
        for(auto host:catalog.at("hosts")){
            int id=host.at("id");
            if(!mine)for(auto& v:host.at("variants")){
                const auto& optional=extra.at(id);
                std::copy(optional.begin(),optional.end(),v.at("skills").begin());
            }
            candidates.insert(candidates.begin(),host);
        }
        int n=0,l2=0,l3=0;
        std::set<int> ids;
        for(auto& p:candidates){
            int id=p.at("id");
            auto in=[&](const char* key){const auto& list=catalog.at("bp").at(key);
                return std::find(list.begin(),list.end(),id)!=list.end();};
            if(in("ban0")||(l2>=2&&in("limit2"))||(l3>=3&&in("limit3"))||!ids.insert(id).second)continue;
            l2+=in("limit2");l3+=in("limit3");
            const auto& v=pick(p.at("variants"));
            BattlePetMessage msg;
            msg.pet_id=id;msg.chosen_skills_id=v.at("skills").get<std::array<int,5>>();
            msg.trust_bar=v.at("trustBar");msg.oracle_on=v.at("oracle");msg.common_trait_id=v.at("traitId");
            auto& cfg=msg.cultivate_cfg;cfg.cultivate=true;
            const auto& c=v.at("cultivate");
            cfg.ev=c.at("ev").get<std::array<int,6>>();cfg.nature_id=c.at("natureId");
            cfg.hp_cap20=c.at("hpCap20");cfg.guild_boost=c.at("guild");cfg.annual_bonus=c.at("annual");
            cfg.inscriptions=v.at("marks").at(gen()%2?"280":"310").get<std::array<int,3>>();
            cfg.title_id=pick(catalog.at("titles")).at("id");
            const auto& rs=catalog.at("resistance");
            const auto& preset=rs.at(std::generate_canonical<double,32>(gen)<rs.at("highProbability").get<double>()?"high":"normal");
            cfg.resist.enabled=true;
            cfg.resist.damage=preset.at("damage").get<std::array<int,3>>();
            cfg.resist.complete_immunity=rs.at("completeImmunity");
            for(bool ctrl:{true,false}){
                std::vector<int> ids;
                if(ctrl)for(auto& [key,val]:rs.at("frequency").items())ids.push_back(std::stoi(key));
                else ids=rs.at("weak").get<std::vector<int>>();
                auto& slots=ctrl?cfg.resist.control:cfg.resist.uncontrol;
                int j=0;
                for(int pct:preset.at(ctrl?"control":"uncontrol")){
                    std::vector<int> weights;
                    for(int code:ids)weights.push_back(ctrl?rs.at("frequency").at(std::to_string(code)).get<int>():1);
                    int k=std::discrete_distribution<int>(weights.begin(),weights.end())(gen);
                    slots[j++]={ids.at(k),pct};ids.erase(ids.begin()+k);
                }
            }
            team[n++]=PetFactory::create_pet(msg);
            if(n==6)break;
        }
        REQUIRE(n==6);
        std::shuffle(team.begin(),team.end(),gen);return team;
    };
    auto a=side(seed%2==0);auto b=side(seed%2!=0);
    MedicineStock meds;
    for(auto& [id,count]:catalog.at("medicines").items())meds.emplace(std::stoi(id),count.get<int>());
    std::array<std::vector<int>,2> gear;
    for(auto& parts:gear){
        std::vector<int> weights,ids;
        for(auto& suit:catalog.at("suits"))weights.push_back(suit.at("weight"));
        parts=catalog.at("suits").at(std::discrete_distribution<int>(weights.begin(),weights.end())(gen)).at("parts").get<std::vector<int>>();
        weights.clear();
        for(auto& [key,w]:catalog.at("goggles").items()){ids.push_back(std::stoi(key));weights.push_back(w);}
        parts.push_back(ids.at(std::discrete_distribution<int>(weights.begin(),weights.end())(gen)));
    }
    ScenarioBattle m(a,b,meds,meds,gear,true);
    m.ctx().seed_rng(seed);m.ctx().max_rounds=catalog.at("rounds");m.ctx().enable_tape(true);
    m.start();
    std::vector<StateSample> tape;
    std::set<int> entered;
    for(int step=0;;++step){
        auto& t=m.ctx().tape_;
        REQUIRE(!t.overflowed());
        for(auto& f:t.samples()){
            if(record)tape.push_back(f);
            for(int s:{0,1})if(f.pet_id[s]>0){
                entered.insert(f.pet_id[s]);
                if(f.hp[s]<0||f.hp[s]>f.max_hp[s]){
                    std::cerr<<"out of bounds seed="<<seed<<" round="<<f.round<<" side="<<s
                        <<" pet="<<f.pet_id[s]<<" hp="<<f.hp[s]<<"/"<<f.max_hp[s]<<" foe="<<f.pet_id[1-s]<<"\n";
                    for(auto& frame:t.samples())for(auto& e:frame.events)
                        std::cerr<<" published "<<frame.seq<<" actor="<<e.actor<<" target="<<e.target<<" skill="<<e.skill_id
                          <<" damage="<<e.damage_kind<<" amount="<<e.amount<<"\n";
                }
                REQUIRE(f.hp[s]>=0&&f.hp[s]<=f.max_hp[s]);
            }
            if(!replay)for(auto& e:f.events)if(e.type==EventType::EVENT_SKILL_USED&&e.actor>=0&&e.actor<2){
                auto it=hits.find({f.pet_id[e.actor],e.skill_id});
                if(it!=hits.end())++it->second;
            }
        }
        t.clear_delivered();
        if(m.state()==State::FINISHED)break;
        REQUIRE(step<300);
        bool submitted=false;
        for(int s:{0,1}){
            auto legal=server::compute_legal_actions(m.ctx(),s);
            if(!legal.can_act)continue;
            std::vector<std::pair<Action,int>> options;
            if(legal.can_skip)options.emplace_back(Action::NONE,0);
            for(auto& x:legal.skills)if(x.usable)options.emplace_back(Action::SELECT_SKILL,x.index);
            for(auto& x:legal.pets)if(x.usable)options.emplace_back(Action::CHOOSE_PET,x.slot);
            for(auto& x:legal.medicines)if(x.usable)options.emplace_back(Action::USE_MEDICINE,x.index);
            REQUIRE(!options.empty());
            auto [act,idx]=pick(options);m.submit_operation(s,act,idx);submitted=true;break;
        }
        REQUIRE(submitted);
    }
    if(!replay)for(int id:entered)seen[id]++;
    return tape;
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    std::ifstream("builds-all.json")>>catalog;
    Json cfg,bp;
    std::ifstream("builds-92.json")>>cfg;
    std::ifstream("pvpBan.json")>>bp;
    for(auto& item:bp.at("data")){
        int q=item.at("quantity");
        REQUIRE(q==0||q==2||q==3);
        catalog["bp"][q==0?"ban0":q==2?"limit2":"limit3"]=item.at("name");
    }
    for(auto& p:cfg.at("pets")){
        int id=p.at("id");
        if(!extra.count(id))continue;
        catalog["hosts"].push_back(p);
        for(auto& v:p.at("variants"))for(int move:v.at("skills"))hits[{id,move}]=0;
        for(int move:extra.at(id))hits[{id,move}]=0;
    }
    REQUIRE(catalog.at("hosts").size()==2&&hits.size()==19);
    std::cout.setstate(std::ios::failbit);
    for(int i=1;i<=3000;++i){
        std::cerr<<"seed="<<i<<"\n";auto trace=game(i,i<=100,false);
        if(i<=100){REQUIRE(!trace.empty());REQUIRE(trace==game(i,true,true));}
        if(i%100==0)std::cerr<<"games="<<i<<" replays="<<std::min(i,100)<<std::endl;
    }
    std::cout.clear();
    for(auto& [key,n]:hits)std::cerr<<key.first<<"/"<<key.second<<" used="<<n<<"\n";
    for(auto& [key,n]:hits)REQUIRE(n>0);
    for(auto& [id,moves]:extra){
        REQUIRE(seen[id]>0);
        std::cerr<<id<<" 出场局数="<<seen[id]<<std::endl;
    }
    std::cerr<<"games=3000 errors=0 replays=100/100 used="<<hits.size()<<"/19\n";
}
