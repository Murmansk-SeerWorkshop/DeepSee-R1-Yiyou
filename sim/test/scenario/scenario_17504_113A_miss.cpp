// 参考战之狂热 S4-1 受击、3586-38119-攻-0-67。未命中没有受击回报。
// 以全血且没有护盾的英卡洛斯用药，圣甲·盖亚只打天威凛怒拳。核对双方可见的体力、等级和 PP。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
const std::array<fix42::Side,2> teams{{
    {R"({"party":[{"petId":3586,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38119,26057,26056,31894,31897],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
    {R"({"party":[{"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
}};
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int failed=0;
    for(int side:{0,1}){
        auto t=teams;
        if(side)std::swap(t[0],t[1]);
        int misses=0,hits=0;
        for(int seed=1;seed<=120;++seed){
            LocalBattleControl ctl;
            auto id=fix42::open(ctl,t,seed);
            auto before=J::parse(ctl.inspect(id)->state_json);
            std::array<int,2> moves{0,19368};
            if(side)std::swap(moves[0],moves[1]);
            fix42::submit(ctl,id,moves);
            const auto after=J::parse(ctl.inspect(id)->state_json);
            const auto& me=after.at(side?"player1":"player0").at("pet");
            const auto& foe=after.at(side?"player0":"player1").at("pet");
            if(me.at("hp")<me.at("maxHp")){++hits;continue;}
            ++misses;
            auto pp=J::array();
            for(auto& m:foe.at("skills"))pp.push_back(m.at("pp"));
            const auto l=me.at("levels");
            bool ok=l==J{0,0,0,0,0,0} && pp==J{4,5,5,20,5};
            failed+=!ok;
            std::cout<<(ok?"OK":"FAIL")<<" side="<<side<<" seed="<<seed<<" hp="<<me.at("hp")
                     <<" levels="<<l<<" foePP="<<pp<<std::endl;
        }
        std::cout<<"hits="<<hits<<" misses="<<misses<<std::endl;
        if(!misses||!hits)return 2;
    }
    std::cout<<"failed="<<failed<<std::endl;
    return failed?1:0;
}
