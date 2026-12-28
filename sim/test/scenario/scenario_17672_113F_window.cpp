// 乔列尼德篇 M2-5：伤害低于 300 后，下两回合行动后附加固定伤害。
// 开局用龙寤揭天打喝药的柯尔霍德。次轮先三雾影界天断回合，乔列尼德才用千秋霸业。
// 先断成功不得提前扣血。对照只摘 793。不消回合时另验能造成实际掉血。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
static J run(int s,unsigned seed,bool purge,bool off) {
    J a=J::parse(R"({"petId":3524,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38075,38074,29142,25893,38076],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"), b=J::parse(R"({"petId":3432,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38552,38551,29465,25652,38553],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
    if(off)a["disabledEffects"]["skillEffects"]=J::array({793});
    auto side=[](const J &v){
        return fix42::Side{J{{"party",J::array({v})}}.dump(),{1301035,1301036,1301037,1301038,1301040}};
    };
    std::array<fix42::Side,2> teams{side(a),side(b)};
    if(s)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J history=J::array();
    for(auto moves:{std::array<int,2>{38075,0},std::array<int,2>{25893,purge?38551:0}}){
        if(s)std::swap(moves[0],moves[1]);
        fix42::submit(ctl,id,moves);
        J v=J::parse(ctl.inspect(id)->state_json);
        const auto &pet=v.at(s?"player0":"player1").at("pet");
        const auto &self=v.at(s?"player1":"player0").at("pet");
        history.push_back({pet.at("hp"),pet.at("skills").at(1).at("pp"),self.at("skills").at(3).at("pp")});
    }
    return history;
}
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int bad=0;
    for(int s:{0,1}){
        int pairs=0,wrong=0;
        for(unsigned seed=1;seed<=16;++seed){
            auto a=run(s,seed,true,false),b=run(s,seed,true,true);
            auto c=run(s,seed,false,false),d=run(s,seed,false,true);
            if(a[0]!=b[0]||c[0]!=d[0])++wrong;
            if(c[1][0]>=d[1][0]||a[1][1]>=a[0][1]||a[1][2]>=a[0][2])continue;
            if(!pairs)std::cout<<"侧="<<s<<" 种子="<<seed<<" 先断="<<a<<" 摘除="<<b<<" 不断="<<c<<" 摘除="<<d<<std::endl;
            ++pairs;
            wrong+=a[1][0]!=b[1][0];
        }
        bool ok=pairs>0&&wrong==0;
        std::cout<<(ok?"OK":"FAIL")<<" 侧="<<s<<" 有效配对="<<pairs<<" 不符="<<wrong<<std::endl;
        bad+=!ok;
    }
    return bad?1:0;
}
