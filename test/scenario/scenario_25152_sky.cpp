// effect_icon 976/1272，moves 32441、26323、26324、32443、32444。
// 同一工厂和正式动作，观测生命、强化、状态、PP、先手顺序。无150威力，王技也是先三。
#include "add05_match.h"
using namespace add05;
namespace {
constexpr int waitTurn=kPass;
BattlePetMessage base(){
    BattlePetMessage v;v.pet_id=3697;v.trust_bar=true;
    v.chosen_skills_id={32441,26323,26324,32443,32444};
    return v;
}
ElfPet sky(int hp=6000,int speed=400){
    auto v=base();v.numerical_base={100,100,100,100,speed,6000};
    auto a=PetFactory::create_pet(v);a.hp=hp;return a;
}
int panel(int ev,int mark){
    auto v=base();auto& x=v.cultivate_cfg;x.cultivate=true;
    x.ev[4]=ev;x.inscriptions[0]=mark;
    Match m(PetFactory::create_pet(v),rival());return m.hp(0);
}
ElfPet opp(int speed=200,int hp=6000){
    return sure(make_pet(2,"对手",{10004,20017,20020,20027,32443},speed,100,hp));
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    int h=panel(0,0);
    eq(1272,false,"速度学习力同时加体",63,panel(252,0)-h);
    eq(1272,false,"42314刻印体113和速26同时计入",139,panel(0,42314)-h);
    {
        auto v=lineup(sky(6000,100));v[1].hp=0;
        Match down(v,lineup(opp(450)));down.play(2,1);
        check("一只阵亡使属性抢先",down.first()==0);
        Match normal(sky(6000,100),opp(450));normal.play(2,1);
        check("空席不算死亡",normal.first()==1);
        Match full(sky(),opp());full.play(2,waitTurn);
        check("灵威全强化",level_sum(full,0)>=6);
    }
    {
        auto t=lineup(sky(6000,100));
        for(int j=1;j<6;++j){t[j]=rival();t[j].hp=0;}
        Match m(t,lineup(opp(600)));m.play(2,4);check("五只阵亡越过先三",m.first()==0);
    }
    int lows=0;
    for(int i=1;i<=200;++i){
        Match m(sky(),opp(200,5900),i);m.play(waitTurn,2);
        check("高血免毒",!m.status(0));
        int n=level_sum(m,1);check("50%全降或全不降",n==0||n==-6);lows+=n==-6;
    }
    std::cerr<<"50% "<<lows<<"/200"<<std::endl;
    check("高血两个分支均出现",lows>65&&lows<135);
    {
        Match m(sky(5500),opp());m.play(waitTurn,waitTurn);
        check("低血全降",level_sum(m,1)==-6);
        Match e(sky(),opp());e.play(waitTurn,2);
        check("相等无免控无降级",e.status(0)&&level_sum(e,1)==0);
        Match b(team(opp(),sky(5500)),lineup(opp()));b.play(11,waitTurn);
        check("换入后低血分支",level_sum(b,1)==-6);
    }
    {
        // 奔逸绝尘第一击固定吸200。以同种子同防御的无魂印席作对照。
        auto v=sky(5500);auto u=v;u.soulMark=SoulMark{};
        Match m(v,opp(500)),p(u,opp(500));m.play(waitTurn,4);p.play(waitTurn,4);
        check("低血攻击和固定均减半，兼有降攻",5500-m.hp(0)<=(5500-p.hp(0)+1)/2);
    }
    {
        Match m(sky(),opp());m.play(3,0);
        check("奔逸封攻，吸取200",m.hp(0)==6000&&m.hp(1)<5800);
        Match a(sky(),opp());a.play(1,2);
        check("苍鹰免反或先麻痹",!a.status(0)&&a.status(1));
        Match b(sky(),opp(500));b.play(0,1);check("逆卷快于高速移动",b.first()==0&&pp(b,0,0)==4);
        Match c(sky(),opp());c.play(4,3);
        check("第五附速伤并封技能回体",c.hp(1)<5800&&pp(c,0,4)==4);
    }
    return finish();
}
