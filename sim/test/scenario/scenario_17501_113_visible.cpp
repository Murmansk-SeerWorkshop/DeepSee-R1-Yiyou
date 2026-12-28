// 先决条件关闭时，与仅去掉该条的同种子对照比较双方可见面板。
// 1799 参考总账第253行的四场实机。1959 蓓丽安特 M5-1、阿克希亚 M1-1。
// 1959、1398 统一依据实测。
// 训练配招和培养取 builds.json 的 310 档。以实际体力、异常和招式格作为判据。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Case {int effect,move; const char *config;};
const char *foe=R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const Case cases[]={
    {1799,37881,R"({"petId":4749,"oracle":false,"trustBar":false,"traitId":2144,"skills":[37881,29025,29026,37882,37883],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1799,38452,R"({"petId":4921,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38451,29391,29390,38450,38452],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1799,37141,R"({"petId":3763,"oracle":true,"trustBar":false,"traitId":2146,"skills":[29020,32789,26486,32785,37141],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,38391,R"({"petId":4903,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38392,29352,29351,38391,38393],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,36613,R"({"petId":4510,"oracle":false,"trustBar":false,"traitId":1349,"skills":[36614,36613,28317,28316,28318],"cultivate":{"ev":[200,254,0,0,0,56],"natureId":0,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,37349,R"({"petId":4643,"oracle":false,"trustBar":false,"traitId":2146,"skills":[37352,28723,28722,37349,37353],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,36696,R"({"petId":4329,"oracle":true,"trustBar":false,"traitId":2146,"skills":[35664,27863,27862,35660,36696],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,38284,R"({"petId":4875,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38283,29276,29275,38282,38284],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1959,38524,R"({"petId":4942,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38522,29444,29445,38523,38524],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1398,37354,R"({"petId":4644,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37357,28726,28725,37354,37358],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1398,35809,R"({"petId":4358,"oracle":true,"trustBar":false,"traitId":2146,"skills":[35813,27934,27933,35809,38358],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1398,37963,R"({"petId":4147,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37963,34698,27396,27395,38437],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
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
