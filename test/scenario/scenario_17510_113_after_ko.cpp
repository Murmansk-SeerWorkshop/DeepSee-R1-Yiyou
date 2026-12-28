// 826、1268 只奖励击败，未击败的出招不能给 38461 提供可断回合。依据原文及 实测。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Case {int effect,move; const char *config;};
const Case cases[]={
    {1268,38283,R"({"petId":4875,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38283,29276,29275,38282,38284],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {826,35950,R"({"petId":4387,"oracle":false,"trustBar":false,"traitId":2146,"skills":[35946,27999,28000,35950,35951],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
};
fix42::Side side(J v){
    return {J{{"party",J::array({v})}}.dump(),{1301035,1301036,1301037,1301038,1301040}};
}
J panel(LocalBattleControl& ctl, LocalBattleControl::Id id,int actor){
    auto s=J::parse(ctl.inspect(id)->state_json);
    J both=J::array();
    for(int i:{actor,1-actor}){
        auto& data=s.at(i?"player1":"player0");
        auto& p=data.at("pet");
        J pp=J::array(),st=J::array();
        for(const auto& skill:p.at("skills"))pp.push_back(skill.at("pp"));
        for(const auto& a:data.at("abnormalStates"))st.push_back({a.at("id"),a.at("remaining")});
        both.push_back({p.at("hp"),st,pp,p.at("levels")});
    }
    return both;
}
// 以对手实际失血确认至少一次有效攻击。招式可不扣费，也可能在回合末回满。
J duel(Case test,int actor,unsigned seed,bool without){
    J v=J::parse(R"({"petId":4184,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38461,29019,34894,27494,34895],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
    J gaia=J::parse(test.config);
    if(without)gaia["disabledEffects"]["skillEffects"]=J::array({test.effect});
    std::array<fix42::Side,2> teams{side(v),side(gaia)};
    if(actor)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J history=J::array({panel(ctl,id,actor)});

    std::vector<std::array<int,2>> moves{{0,test.move},{38461,0}};
    for(auto a:moves){
        if(ctl.inspect(id)->terminal)break;
        if(actor)std::swap(a[0],a[1]);
        fix42::submit(ctl,id,a);
        history.push_back(panel(ctl,id,actor));
    }
    return history;
}
}
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int failures=0;
    for(auto c:cases)for(int side:{0,1}){
        int used=0,changed=0;
        try{
            for(unsigned seed=1;seed<=12;++seed){
                auto a=duel(c,side,seed,false),b=duel(c,side,seed,true);
                unsigned t=2;
                if(a.size()<=t||b.size()<=t)continue;
                used+=a[t-1][0][0]<a[0][0][0] && a[t-1][0][2]!=a[t][0][2];
                changed+=a!=b;
                if(seed==1||(a!=b&&changed==1))std::cout<<c.move<<" side="<<side<<" seed="<<seed<<" on="<<a<<" off="<<b<<std::endl;
            }
        }catch(const std::exception& e){std::cout<<"ERROR "<<c.move<<" "<<e.what()<<std::endl;++failures;continue;}
        bool ok=used>0&&changed==0;
        std::cout<<(ok?"OK":"FAIL")<<" effect="<<c.effect<<" move="<<c.move<<" side="<<side<<" used="<<used<<" changes="<<changed<<std::endl;
        failures+=!ok;
    }
    std::cout<<"failed="<<failures<<std::endl;
    return failures?1:0;
}
