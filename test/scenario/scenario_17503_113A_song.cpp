// 参考圣谕邪魇 M3-2、实测-镜-0-56，双方未翻倍时均应立即提升攻速命。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
const std::array<fix42::Side,2> teams{{
    {R"({"party":[{"petId":4554,"oracle":false,"trustBar":false,"traitId":1349,"skills":[36856,28442,28441,36851,36857],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
    {R"({"party":[{"petId":4554,"oracle":false,"trustBar":false,"traitId":1349,"skills":[36856,28442,28441,36851,36857],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
}};
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int failed=0,branch[2][2]{};
    for(int seed=1;seed<=16;++seed){
        LocalBattleControl ctl;
        auto id=fix42::open(ctl,teams,seed);
        std::array<bool,2> doubled{};
        for(int i=0;i<4;++i){
            int move=i?0:28442;
            fix42::submit(ctl,id,{move,move});
            const auto s=J::parse(ctl.inspect(id)->state_json);
            for(int side:{0,1}){
                auto v=s.at(side?"player1":"player0").at("pet").at("levels");
                if(i==0){
                    doubled[side]=v[1]==2;
                    ++branch[side][doubled[side]];
                }
                const int n=std::array<int,4>{2,3,4,4}[i];
                J want=doubled[side]?J{2,2,2,2,2,2}:J{n,1,1,1,n,n};
                bool ok=v==want;
                failed+=!ok;
                std::cout<<(ok?"OK":"FAIL")<<" seed="<<seed<<" side="<<side<<" turn="<<i+1
                         <<" expected="<<want<<" actual="<<v<<std::endl;
            }
        }
    }
    for(auto& s:branch)if(!s[0]||!s[1])return 2;
    std::cout<<"failed="<<failed<<std::endl;
    return failed?1:0;
}
