// 薇尔诗 M5-5：首轮沙海给盖亚挂两轮减粉，第二次可消。盖亚连续用体力药，没有自行开窗。
// 同时关掉同招 2492，避免另挂封属锁切。仅启用 2228 时，第二轮才能断到，令盖亚烧伤、冻伤。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Case {int effect,move; const char *config;};
const char *foe=R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})";
const Case cases[]={
    {2228,38420,R"({"petId":4000,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38422,38421,29371,38420,38423],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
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
    J gaia=J::parse(foe);
    v["disabledEffects"]["skillEffects"]=without?J::array({2492,2228}):J::array({2492});
    std::array<fix42::Side,2> teams{side(v),side(gaia)};
    if(actor)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J history=J::array({panel(ctl,id,actor)});

    std::vector<std::array<int,2>> moves{{test.move,0},{test.move,0}};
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
                if(a[1]!=b[1])throw std::runtime_error("第一轮对照有差");
                used+=a[1][1][0]<a[0][1][0]&&a[1][0][2]!=a[2][0][2];
                bool burn=false,frost=false;
                for(const auto& st:a[2][1][1]){
                    burn|=st[0]==2;
                    frost|=st[0]==5;
                }
                changed+=burn&&frost&&b[2][1][1].empty();
                if(seed==1||(a!=b&&changed==1))std::cout<<c.move<<" side="<<side<<" seed="<<seed<<" on="<<a<<" off="<<b<<std::endl;
            }
        }catch(const std::exception& e){std::cout<<"ERROR "<<c.move<<" "<<e.what()<<std::endl;++failures;continue;}
        bool ok=used>0&&changed>0;
        std::cout<<(ok?"OK":"FAIL")<<" effect="<<c.effect<<" move="<<c.move<<" side="<<side<<" used="<<used<<" changes="<<changed<<std::endl;
        failures+=!ok;
    }
    std::cout<<"failed="<<failures<<std::endl;
    return failures?1:0;
}
