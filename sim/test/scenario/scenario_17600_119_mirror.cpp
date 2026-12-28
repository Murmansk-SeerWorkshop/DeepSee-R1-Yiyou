// 帝皇之戎 S1、实测。两席都要有副位，第一击接管，第二击阵亡。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int s:{0,1}){
        auto a=lineup(make_pet(4950,"帝皇之戎",{38567,29467,29466,38566,38568},
                               200,150,1009,official_mark(4950,2552)));
        a[1]=make_pet(3056,"圣甲·盖亚",{19368,24780,24779,19366,19369},250,1500,3000);
        Match m(a,a);
        auto attack=[&](int i){m.play(s?i:-2,s?-2:i);};
        attack(11);
        attack(0);
        result(2552,s,"1009",std::to_string(m.hp(s)));
        if(m.hp(s)>0){
            attack(0);
            result(2552,s,"0",std::to_string(m.hp(s)));
        }
    }
    REQUIRE(failures==0);
}
