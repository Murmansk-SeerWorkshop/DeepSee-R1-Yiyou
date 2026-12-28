// 使用同种子同面板的无魂印席测试攻防增减，预期取自 effect_icon 2572/2573/2569。
// 只比客户端最终血条、状态与可见层数。药量、状态和已公开的对手招式另由实录重放校验。
#include "add05_match.h"
using namespace add05;
namespace {
ElfPet actual(int id,int hp,int speed=500){
    BattlePetMessage v;v.pet_id=id;v.trust_bar=true;v.oracle_on=id!=4969;
    v.numerical_base={100,100,100,100,speed,6000};
    if(id==4969)v.chosen_skills_id={38656,29522,29523,38657,38658};
    if(id==3396)v.chosen_skills_id={30894,29525,25554,16325,37363};
    if(id==3592)v.chosen_skills_id={31926,29524,26073,31928,31929};
    auto p=PetFactory::create_pet(v);p.hp=hp;
    return p;
}
int receive(int hp,bool soul){
    auto a=actual(3592,hp);
    if(!soul)a.soulMark=SoulMark{};
    auto b=sure(rival(400,400));Match m(a,b);
    m.play(kPass,0);
    return hp-m.hp(0);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    int plain=receive(6000,false);
    check("修罗对照组实际扣血",plain>0);
    for(auto [hp,pct]:{std::pair{6000,70},{3601,70},{3600,40},{1201,40},{1200,10}}){
        int d=receive(hp,true);
        std::cerr<<"攻防 "<<hp<<" "<<plain<<" "<<d<<"\n";
        check("修罗减伤分界"+std::to_string(hp),std::abs(d*100-plain*pct)<=100);
    }
    {
        // 对手速度低，自己连续先出手。中间没有受到任何强化。
        Match a(actual(4969,6000),rival(100,100,30000));
        a.play(0,kPass);int first=30000-a.hp(1);a.play(0,kPass);
        check("米铃娜先手后下次攻击提升",first>0&&30000-first-a.hp(1)>first);
    }
    {
        // 四次对手先手，每次增加25%，下场后失效。
        Match a(actual(4969,6000,100),rival(700,100,30000));
        for(int i=0;i<4;++i)a.play(kPass,1);
        a.play(kPass,0);check("四次后手免伤且未损血",a.hp(0)==6000);
        a.play(11,kPass);a.play(10,0);
        check("重新登场不能继承满闪避",a.hp(0)<6000);
    }
    return finish();
}
