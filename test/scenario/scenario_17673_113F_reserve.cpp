// 卫岳 S2、S4 和盖亚 S1-2。保留真实训练替补，能走到回合结束后。
// 开盾、反击、在场减疗消失、回复 1 点及出招后轮末回血。双盾局盖亚只喝药。
// 以 4510 与 3056 两组体力为参照，检查死切菜单出现前双方可见体力。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    const J y=J::parse(R"({"petId":4510,"oracle":false,"trustBar":false,"traitId":1349,"skills":[36614,36613,28317,28316,28318],"cultivate":{"ev":[200,254,0,0,0,56],"natureId":0,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"),g=J::parse(R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"),bench=J::parse(R"({"petId":3524,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38075,38074,29142,25892,38076],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
    auto team=[&](const J &front){
        return fix42::Side{J{{"party",J::array({front,bench})}}.dump(),{1301035,1301036,1301037,1301038,1301040}};
    };
    int bad=0;
    for(int s:{0,1})for(bool dual:{false,true})for(unsigned seed:{45196u,297865u,36613u}){
        std::array<fix42::Side,2> pair{team(y),team(g)};
        if(s)std::swap(pair[0],pair[1]);
        LocalBattleControl ctl;
        auto id=fix42::open(ctl,pair,seed);
        if(dual)fix42::submit(ctl,id,{0,0});
        const int hit=dual?0:19366;
        fix42::submit(ctl,id,{s?hit:36613,s?36613:hit});
        auto v=ctl.inspect(id);
        auto data=J::parse(v->state_json);
        const auto &hero=data.at(s?"player1":"player0").at("pet");
        const auto &foe=data.at(s?"player0":"player1").at("pet");
        bool ok=!v->terminal && hero.at("id")==4510 && hero.at("hp")==0 &&
             foe.at("id")==3056 && foe.at("hp")==(dual?1:371);
        std::cout<<(ok?"OK":"FAIL")<<" 侧="<<s<<" 双盾="<<dual<<" 种子="<<seed
                 <<" 卫岳="<<hero.at("hp")<<" 盖亚="<<foe.at("hp")<<" 终局="<<v->terminal<<std::endl;
        bad+=!ok;
    }
    return bad?1:0;
}
