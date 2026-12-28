// 实测：未消除不补，消除后异常未生效才补。
// 1370 无可断回合不禁疗。免异常次数在受控前后各实打一招现代烧伤。
#include "add10_match.h"
using namespace add10;
namespace {
ElfPet eye(int omit){
    BattlePetMessage m;
    m.pet_id=3797;
    m.oracle_on=true;
    m.chosen_skills_id={32954,26567,26568,32956,32957};
    m.numerical_base={160,160,160,160,500,6000};
    m.disabled_effects.soul_marks={2347,1375};
    if(omit)m.disabled_effects.skill_effects={omit};
    return PetFactory::create_pet(m);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto q=sure(make_pet(2,"被测方",{17338,20027,34184,20017,10004},100,100,60000));
    for(int omit:{0,1370}){
        Match m(eye(omit),q);
        m.play(kPass,0);
        m.play(4,kPass);
        check("1370成功害怕",m.status(1,6)==!omit);
        Match n(eye(omit),q);
        n.play(4,kPass);
        int hit=n.hp(1);
        n.play(kPass,1);
        check("1370无窗口次轮可恢复",n.hp(1)>hit);
        n.play(kPass,1);
        check("1370第三轮恢复",n.hp(1)>hit);
    }
    for(int omit:{0,1159}){
        Match m(eye(omit),q);
        m.play(kPass,3);
        check("1159强化前置",m.level(1)==2);
        m.play(0,2);
        check("1159吸强免一次",m.status(0,2)==bool(omit));
        m.play(kPass,2);
        check("1159再烧可落地",m.status(0,2));
    }
    return finish();
}
