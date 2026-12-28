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
    {1138,32175,R"({"petId":3637,"oracle":false,"trustBar":false,"traitId":2144,"skills":[32177,26195,26194,32175,32178],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1138,35797,R"({"petId":4355,"oracle":false,"trustBar":false,"traitId":2146,"skills":[35796,27926,27925,35794,35797],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1370,33694,R"({"petId":3940,"oracle":true,"trustBar":false,"traitId":2144,"skills":[33691,29135,26920,33693,33694],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1399,34599,R"({"petId":4126,"oracle":false,"trustBar":false,"traitId":2146,"skills":[34598,27348,27347,34594,34599],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1399,37337,R"({"petId":3797,"oracle":true,"trustBar":false,"traitId":2144,"skills":[29446,32956,26568,32954,37337],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1399,37808,R"({"petId":3740,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37807,37806,28972,26427,37808],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1423,38461,R"({"petId":4184,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38461,29019,34894,27494,34895],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1471,38461,R"({"petId":4184,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38461,29019,34894,27494,34895],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1471,37509,R"({"petId":4676,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37510,28809,28808,37509,37511],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1471,38492,R"({"petId":4933,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38493,29426,29425,38492,38494],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1471,35940,R"({"petId":4386,"oracle":false,"trustBar":false,"traitId":1349,"skills":[35944,27997,27996,35940,35945],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1471,36295,R"({"petId":4450,"oracle":true,"trustBar":false,"traitId":2146,"skills":[36301,28167,28166,36295,36303],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1756,38633,R"({"petId":3311,"oracle":true,"trustBar":false,"traitId":1349,"skills":[38634,38633,29507,29506,38635],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1756,37930,R"({"petId":4761,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37929,29056,29055,37928,37930],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1864,36163,R"({"petId":4426,"skills":[36163,36164,36165,36166,36167],"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2452,38354,R"({"petId":4895,"skills":[38354,38355,38359,38360,29328],"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2498,38494,R"({"petId":4933,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38493,29426,29425,38492,38494],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2498,38420,R"({"petId":4000,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38422,38421,29371,38420,38423],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1294,38451,R"({"petId":4921,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38451,29391,29390,38450,38452],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1294,28906,R"({"petId":4697,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37684,28907,28906,37683,37685],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {1294,38064,R"({"petId":3532,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38064,25915,25916,31615,31616],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {2123,37195,R"({"petId":3613,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37194,37193,28646,26131,37195],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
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
