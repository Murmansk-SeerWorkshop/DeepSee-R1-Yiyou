// 4717 M3-4 记载模拟器在未消除时直接返回，真实服未明。按对齐规矩覆盖旧裁定。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Case {int effect,move; const char *config;};
const char *foe=R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const Case cases[]={
    {2034,37751,R"({"petId":4717,"oracle":false,"trustBar":false,"traitId":2146,"skills":[28942,37751,28941,37749,37752],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2034,38171,R"({"petId":4853,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38172,29216,29215,38171,38173],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2034,38433,R"({"petId":4915,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38432,29379,29378,38431,38433],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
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
    J v=J::parse(test.config);
    if(without)v["disabledEffects"]["skillEffects"]=J::array({test.effect});
    std::array<fix42::Side,2> teams{side(v),side(J::parse(foe))};
    if(actor)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J history=J::array({panel(ctl,id,actor)});
    for(int i=0;i<3&&!ctl.inspect(id)->terminal;++i){
        std::array<int,2> a{i?0:test.move,i?19368:0};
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
        int hits=0,changed=0;
        for(unsigned seed=1;seed<=8;++seed){
            const auto a=duel(c,side,seed,false),b=duel(c,side,seed,true);
            hits+=a.at(1).at(1).at(0)<a.at(0).at(1).at(0);
            if(a!=b)++changed;
            if(seed==1 || (a!=b&&changed==1))
                std::cout<<c.effect<<" move="<<c.move<<" side="<<side<<" seed="<<seed
                         <<" actual="<<a<<" control="<<b<<std::endl;
        }
        bool ok=hits>0&&changed==0;
        std::cout<<(ok?"OK":"FAIL")<<" effect="<<c.effect<<" move="<<c.move<<" side="<<side
                 <<" hits="<<hits<<" changes="<<changed<<"/8"<<std::endl;
        failures+=!ok;
    }
    std::cout<<"failed="<<failures<<std::endl;
    return failures?1:0;
}
