// 29464 当回合双防和其余四项均 +1，双防从次轮起逐轮多加。
// 参考 4995-29464-空-0-135 的后两轮分别为双防+3、+5；再走一轮检查到期。
// 双方各作一次先发，保留配置中的瞬杀、道具、魂印及战斗初始加成。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
const std::array<fix42::Side,2> teams{{
    {R"({"party":[{"petId":4995,"oracle":false,"trustBar":false,"traitId":2122,"skills":[38549,29464,29463,38548,38550],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
    {R"({"party":[{"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
}};
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int failures=0;
    for(int side:{0,1}){
        auto pair=teams;
        if(side)std::swap(pair[0],pair[1]);
        LocalBattleControl ctl;
        auto id=fix42::open(ctl,pair,45196);
        int i=0;
        for(int defense:{1,3,5,5}){
            std::array<int,2> moves={0,0};
            if(i==0)moves[side]=29464;
            if(i==1)moves[1-side]=19368;
            fix42::submit(ctl,id,moves);
            J s=J::parse(ctl.inspect(id)->state_json);
            J levels=s.at(side?"player1":"player0").at("pet").at("levels");
            J expected={1,1,defense,defense,1,1};
            bool ok=levels==expected;
            std::cout<<(ok?"OK":"FAIL")<<" side="<<side<<" turn="<<++i<<" expected="<<expected
                     <<" actual="<<levels<<" foeHP="<<s.at(side?"player0":"player1").at("pet").at("hp")<<std::endl;
            failures+=!ok;
        }
    }
    return failures?1:0;
}
