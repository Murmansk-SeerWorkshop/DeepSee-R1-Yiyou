// 2156：卫岳落花有意确有盾时应触发，目标护盾及反弹状态影响两侧后续结果。
// 无强、无回合时不补。依据实测。
// 1756 无可断分支按同句式推定。非训练 4426、4895、4629、4685 用库中本人的普通招和第五，培养沿用首份训练配置。
// 仅比较两侧可见结果。受伤后才试回血，追加属性招试封属，追加冰凌试次免，追加圣甲气魄试禁疗。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Case {int effect,move; const char *config;};
const char *foe=R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const char *ice=R"({"petId":4942,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38522,29444,29445,38523,38524],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const char *guard=R"({"petId":4510,"oracle":false,"trustBar":false,"traitId":1349,"skills":[36614,36613,28317,28316,28318],"cultivate":{"ev":[200,254,0,0,0,56],"natureId":0,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const Case cases[]={
    {2156,37259,R"({"petId":4629,"skills":[37259,37260,37261,37262,37263],"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2156,37616,R"({"petId":4685,"skills":[37615,37616,37617,37618,37619],"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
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
    std::array<fix42::Side,2> teams{side(v),side(J::parse(test.effect==1399?ice:test.effect==2156?guard:foe))};
    if(actor)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J history=J::array({panel(ctl,id,actor)});

    std::vector<std::array<int,2>> moves;
    if(test.effect==1423||test.effect==1471)moves.push_back({0,19368});
    if(test.effect==2156)moves.push_back({0,28316});
    moves.push_back({test.move,0});
    if(test.effect==1399)moves.push_back({0,29444});
    if(test.effect==1756)moves.push_back({0,24780});
    if(test.effect==1370)moves.push_back({0,24779});
    if(test.effect==2156)moves.push_back({0,36614});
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
                unsigned t=c.effect==1471||c.effect==1423||c.effect==2156?2:1;
                if(a.size()<=t||b.size()<=t)continue;
                used+=a[t-1][0][2]!=a[t][0][2]||a[t-1][1][0]!=a[t][1][0];
                changed+=a!=b;
                if(seed==1||(a!=b&&changed==1))std::cout<<c.move<<" side="<<side<<" seed="<<seed<<" on="<<a<<" off="<<b<<std::endl;
            }
        }catch(const std::exception& e){std::cout<<"ERROR "<<c.move<<" "<<e.what()<<std::endl;++failures;continue;}
        bool ok=used>0&&(c.effect==2156?changed>0:changed==0);
        std::cout<<(ok?"OK":"FAIL")<<" effect="<<c.effect<<" move="<<c.move<<" side="<<side<<" used="<<used<<" changes="<<changed<<std::endl;
        failures+=!ok;
    }
    std::cout<<"failed="<<failures<<std::endl;
    return failures?1:0;
}
