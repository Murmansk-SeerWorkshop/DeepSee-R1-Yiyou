// 固定免疫与自然抵抗分开验。魂帝 2284 对首登黄鳞、莫妮卡首轮免疫，
// 不靠抽中两次抵抗来开启补偿。体力逐轮抄自 参考实走
// 增3847-4500 和 增3847-3711，双方百分比抗性置零。另据 effect_des 12 排除寄生。
#include "fix42_lab.h"
#include <set>
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
const J emperor=J::parse(R"({"petId":3847,"oracle":true,"trustBar":false,"traitId":2144,"skills":[29011,33207,26687,33205,38455],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"),chan=J::parse(R"({"petId":4500,"oracle":false,"trustBar":false,"traitId":2146,"skills":[28327,36634,36633,36635,28328],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"),
    monika=J::parse(R"({"petId":3711,"oracle":true,"trustBar":false,"traitId":2146,"skills":[38318,38317,29299,26358,38319],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"),gaia=J::parse(R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
fix42::Side team(J pet){
    pet["cultivate"]["resist"]["damage"][2]=0;
    return {J{{"party",J::array({pet})}}.dump(),{1301035,1301036,1301037,1301038,1301040}};
}
int test(int s,int foe){
    bool random=foe==3056;
    int trials=random?96:8,errors=0,doubles=0;
    for(int seed=1;seed<=trials;++seed){
        LocalBattleControl ctl;
        std::array<fix42::Side,2> t{team(random?chan:emperor),team(random?gaia:foe==4500?chan:monika)};
        if(s)std::swap(t[0],t[1]);
        auto id=fix42::open(ctl,t,seed);
        int m=random?36633:29011;
        J hp=J::array();
        const J expected=foe==4500?J::array({574,83,0}):J::array({433,0});
        for(int i=0;i<(random?1:int(expected.size()))&&!ctl.inspect(id)->terminal;++i){
            fix42::submit(ctl,id,{s?0:m,s?m:0});
            auto frame=J::parse(ctl.inspect(id)->state_json);
            auto &target=frame.at(s?"player0":"player1");
            hp.push_back(target.at("pet").at("hp"));
            if(random){
                int count=0;
                for(auto &st:target.at("abnormalStates")){
                    int icon=st.at("id");
                    if(icon==21)continue;
                    if(!std::set<int>{0,6,7,8,9,15,19,22,23,27,39,40,41}.contains(icon))++errors;
                    ++count;
                }
                doubles+=count==2;
            }
        }
        if(!random && (hp!=expected||!ctl.inspect(id)->terminal))++errors;
        if(seed==1)std::cout<<"侧="<<s<<" 对手="<<foe<<" 体力="<<hp<<std::endl;
    }
    const bool ok=!errors&&(!random||doubles>0);
    std::cout<<(ok?"OK":"FAIL")<<" 侧="<<s<<" 对手="<<foe<<" 局数="<<trials<<" 错="<<errors<<" 双控="<<doubles<<std::endl;
    return !ok;
}
}
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int bad=0;
    for(int s:{0,1})for(int foe:{3056,4500,3711})bad+=test(s,foe);
    return bad?1:0;
}
