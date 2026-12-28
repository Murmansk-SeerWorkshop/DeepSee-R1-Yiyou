// 词条 579–581 独立体力、PP，主位死亡由副位接替。帝皇之戎 S1/S2-2
// 实测满血接管，实测离场重计，反真也计入 300。
#include "pets_a_actions.h"
using namespace pets_a;
namespace {
ElfPet rong() {
    return make_pet(4950,"帝皇之戎",{38567,29467,29466,38566,38568},
                    200,150,1009,official_mark(4950,2552));
}
ElfPet foe(int atk) {
    return make_pet(3056,"圣甲·盖亚",{19368,24780,24779,19366,19369},250,atk,3000);
}
int pp(Match& m) {
    int value=m.front(0)["skills"][4]["pp"];
    std::cerr<<"群辰 PP "<<value<<"\n";
    return value;
}
}
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    {
        Match m(rong(),foe(150));
        m.play(-2,0);
        int hurt=m.hp(0);
        REQUIRE(hurt>0 && hurt<1009);
        REQUIRE(pp(m)==5);
        m.play(4,-2);
        result(2581,false,"1009",std::to_string(m.hp(0)));
        result(2581,false,"5",std::to_string(pp(m)));
        m.play(4,-2);
        result(2581,true,std::to_string(hurt),std::to_string(m.hp(0)));
        result(2581,true,"4",std::to_string(pp(m)));
    }
    for(bool switched:{false,true}) {
        auto team=lineup(rong());
        std::swap(team[0],team[1]);
        Match m(team,lineup(foe(150)));
        m.play(11,-2);
        m.play(-2,0);
        int loss=3000-m.hp(1);
        REQUIRE(loss>=150 && loss<300 && !m.status(1));
        if(switched) { m.play(10,-2); m.play(11,-2); }
        m.play(-2,0);
        REQUIRE(3000-m.hp(1)-loss>=150 && 3000-m.hp(1)-loss<300);
        result(2552,switched,switched?"0":"1",std::to_string(m.status(1)));
    }
    for(bool reserve:{false,true}) {
        auto team=lineup(rong());
        if(reserve)std::swap(team[0],team[1]);
        auto attackers=lineup(foe(1500));
        attackers[1]=foe(1500);
        Match m(team,attackers);
        if(reserve)m.play(11,-2);
        m.play(-2,0);
        result(2552,reserve,"1009",std::to_string(m.hp(0)));
        if(m.hp(0)>0) {
            // 实测，御致死返真使钺副位下控，换同面板同招的后排再打。
            if(m.status(1)) m.play(-2,11);
            m.play(-2,0);
            REQUIRE(m.hp(0)==0);
        }
    }
    REQUIRE(failures==0);
}
