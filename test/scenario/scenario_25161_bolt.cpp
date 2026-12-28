// 先三的必暴被取消后转成罚，逐次累加。双席都测。
#include "add05_match.h"
using namespace add05;
namespace {
ElfPet fighter(int pid) {
    BattlePetMessage m;
    m.pet_id=pid;
    m.oracle_on=true;
    m.trust_bar=pid==3994;
    m.numerical_base={200,200,200,200,pid==3994?510:400,12000};
    m.chosen_skills_id={38676,29539,27048,38677,38678};
    return PetFactory::create_pet(m);
}
int count(Match& m,int side,int mark) {
    const auto marks=m.front(side).at("marks");
    for(const auto& v:marks)if(v.at("id")==mark)return v.at("count");
    return 0;
}
}
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int side:{0,1}) {
        auto a=fighter(3994),b=rival(300,100,30000);
        auto m=side?Match(b,a):Match(a,b);
        auto play=[&](int x){m.play(side?kPass:x,side?x:kPass);};
        play(0);
        eq(606,side,"先三首次取消",1,count(m,1-side,606));
        play(2);
        play(0);
        eq(606,side,"属性技不耗下次攻击",2,count(m,1-side,606));
    }
    {
        Match m(fighter(3994),rival(300,100,30000));
        m.play(3,kPass); // 38677 首次含雷且实际暴击，附一层、消耗一层
        eq(606,false,"实际暴击触发罚",0,count(m,1,606));
        m.play(0,kPass);
        eq(606,false,"无雷来源的先三不能附罚",0,count(m,1,606));
        m.play(0,kPass);
        eq(606,false,"无雷来源的连续先三",0,count(m,1,606));
    }
    {
        Match m(fighter(3994),rival(300,100,30000));
        m.play(0,kPass);m.play(3,kPass);
        eq(606,false,"转交后的普通攻击附罚再消费",1,count(m,1,606));
        m.play(0,kPass);
        eq(606,false,"未取消的必暴只能用一次",1,count(m,1,606));
    }
    {
        // 三道雷时 2579 给两次必暴。第一次用掉战斗系，第二次只剩登场必暴。
        // 先三取消后者也会转交，但没有 605 来源，第三次攻击不能因此附罚。
        Match m(fighter(3994),rival(300,100,30000));
        for(int j=0;j<2;++j){m.play(11,kPass);m.play(10,kPass);}
        eq(605,false,"三道雷",3,count(m,0,605));
        m.play(3,kPass);
        eq(606,false,"第一击实际暴击",0,count(m,1,606));
        m.play(0,kPass);
        eq(606,false,"只取消登场必暴",0,count(m,1,606));
        m.play(0,kPass);
        eq(606,false,"转交普通必暴不带雷",0,count(m,1,606));
    }
    return finish();
}
