// 2056 击败回血。无 29211，不让灵魂指引掩盖错误发放的回血。只读回合后双方客户端面板。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 for(int s:{0,1}){
    int up=0,down=0;
    for(int i=1;i<=24;++i){
        auto a=make_pet(3724,"混沌·哈肯萨",{36744,28381,28380,32587,36745},550,6500,30000);a.hp=10000;
        auto b=make_pet(3739,"玛洛迪斯",{19461,32664,26425,32662,32665},200,1200,1100,official_mark(3739,1315));
        Match m(s?b:a,s?a:b,1000003*i);m.play(s?-2:4,s?4:-2);
        bool alive=m.hp(1-s)>0;
        up+=alive;down+=!alive;
        result(2056,s,alive?"10000":"30000",std::to_string(m.hp(s)));
    }
    std::cerr<<"SUMMARY seat="<<s<<" survive="<<up<<" ko="<<down<<"\n";
    REQUIRE(up&&down);
 }
 REQUIRE(failures==0);
}
