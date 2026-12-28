// 多局覆盖圣莫的宁界之律概率免攻，无需假设每次必定命中。
// 实测。38566 命中后吸强翻倍，断 289 成功转下段伤害，860 两门仍在。
// 让一击足够击败御。若未成功转伤，则即使接管掩盖终血也必然看到反真。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int s:{0,1}){
        int drained=0,immune=0;
        for(int i=1;i<=32;++i){
            auto a=lineup(make_pet(3711,"圣光莫妮卡",{29299,38317,38318,29298,38319},
                                   200,1200,1098,official_mark(3711,2492)));
            auto b=lineup(make_pet(12,"波克尔",{10033,10001,10008,20017,10037},250,150,1100));
            b[1]=make_pet(4950,"帝皇之戎",{38567,29467,29466,38566,38568},
                          600,250,1082,official_mark(4950,2552));
            Match m(s?b:a,s?a:b,1000003*i);
            auto play=[&](int u,int v){m.play(s?v:u,s?u:v);};
            play(0,3);play(4,3);REQUIRE(m.hp(1-s)==0);play(-1,11);play(4,3);
            if(m.level(s,0)==0){
                ++drained;
                result(1207,s,"2",std::to_string(m.level(1-s,0)));
                result(2426,s,"1098",std::to_string(m.hp(s)));
                result(1343,s,"1082",std::to_string(m.hp(1-s)));
                result(2426,s,"0",std::to_string(int(m.status(s,7))));
            }else ++immune;
        }
        std::cerr<<"SUMMARY side="<<s<<" drained="<<drained<<" immune="<<immune<<"\n";
        REQUIRE(drained>0 && immune>0);
    }
    REQUIRE(failures==0);
}
