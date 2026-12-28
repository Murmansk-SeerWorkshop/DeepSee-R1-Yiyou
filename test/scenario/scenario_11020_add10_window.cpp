// 实测：未消除不补，消除后异常未生效才补。
// 1399、781 使用同一个可消回合的窗口。2410 由百天浮世络的真实反弹造出异常。
#include "add10_match.h"
using namespace add10;
namespace {
ElfPet build(int id,Bar bar,int omit){
    BattlePetMessage msg;
    msg.pet_id=id;
    msg.oracle_on=true;
    // 只测 1399 时固定关闭双方对照中的 2347，避免轮末诅咒覆盖害怕。
    if(id==3797)msg.disabled_effects.soul_marks={2347};
    msg.chosen_skills_id=bar;
    msg.numerical_base={180,180,180,180,500,6000};
    if(omit)msg.disabled_effects.skill_effects={omit};
    return PetFactory::create_pet(msg);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    Bar eye{22330,14352,32955,29446,37337};
    Bar lady{38273,29269,29270,38274,38275};
    auto enemy=sure(make_pet(2,"对方",{17338,34184,20017,20027,10004},200,100,60000));
    for(int omit:{0,1399}){
        Match m(build(3797,eye,omit),enemy);
        m.play(kPass,0);
        m.play(4,kPass);
        check("1399断成功害怕",m.status(1,6)==!omit);
        Match n(build(3797,eye,omit),enemy);
        n.play(4,1);
        check("1399没断到时不免烧伤",n.status(0,2));
        n.play(kPass,1);
        check("1399第二次不再免",n.status(0,2));
    }
    for(int omit:{0,781}){
        Match m(build(4872,lady,omit),enemy);
        m.play(kPass,0);
        m.play(0,2);
        check("781断成功当轮封属",m.level(1)==(omit?2:0));
    }
    for(int omit:{0,2410}){
        Match m(build(4872,lady,omit),enemy);
        m.play(kPass,kPass);
        m.play(kPass,kPass);
        m.play(kPass,1);
        check("转化前反弹烧伤",m.status(1,2));
        m.play(4,kPass);
        check("2410怀生转疲惫",m.status(1,7)==!omit);
    }
    return finish();
}
