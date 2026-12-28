// 库坦十一招。依据 effect_info + moves 载体参数。卸下魂印隔离技能，19200、19204 带魂印。
#include "add05_match.h"
using namespace add05;
namespace {
constexpr int P=kPass;
ElfPet kit(int speed=450){
    return make_pet(4503,"库坦",{36578,28300,28299,36575,36579},speed,125,6000);
}
ElfPet more(int speed=450){
    return make_pet(4503,"库坦",{28298,36576,36577,36575,36579},speed,125,6000);
}
ElfPet duo(){return make_pet(4503,"库坦",{10366,10391,21325,36575,36579},450,125,6000);}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    {
        auto a=kit();a.hp=2000;
        Match m(a,rival(100,100,30000));
        m.play(1,P);
        check("993无流血/1065恰三分之一",level_sum(m,0)==6&&m.hp(0)==4000&&m.hp(1)==28000);
        m.play(P,P);check("1065空过不恢复",m.hp(0)==4000);
        m.play(2,P);
        check("1862流血/1065使用后恢复",m.status(1,16)&&m.hp(0)==6000);
        m.play(1,P);check("993流血强化翻倍",level_sum(m,0)==18);
    }
    {
        auto a=kit();a.hp=1999;
        Match m(a,rival(100,100,30000));m.play(1,P);
        check("1065低于三分之一",m.hp(0)==5999&&m.hp(1)==26000);
    }
    {
        auto a=kit(150);Match m(a,rival());
        m.play(1,0);
        for(int n=1;n<=3;++n){m.play(3,0);check("843仅下两轮先制，残戮本身先三",m.first()==0);}
        m.play(4,0);check("843窗口已过",m.first()==1);
    }
    {
        auto a=kit(150);Match m(a,rival(300,50,30000));m.play(1,1);
        m.play(4,0);check("843第1轮",m.first()==0);
        m.play(4,0);check("843第2轮",m.first()==0);
        m.play(4,0);check("843第3轮",m.first()==1);
    }
    {
        auto b=make_pet(4600,"斯布林蒂",{28586,37090,28587,37093,37094},300,100,30000);
        Match m(kit(),b);
        m.play(P,0);m.play(2,P);
        check("1862免疫后全槽扣5",!m.status(1,16)&&pp(m,0,0)==0&&pp(m,0,1)==0&&pp(m,0,2)==0&&pp(m,0,3)==1&&pp(m,0,4)==1);
    }
    for(bool off:{false,true}){
        auto a=kit();a.skills[0].pp=2;
        auto b=rival(100,50,30000);
        if(off)b.hood_bank_.add(0,5000,7,0);
        b.shield_bank_.add(0,5000,7,0);
        Match m(a,b);m.play(P,1);m.play(3,P);
        check("1209消两段、1737缺三点",m.level(1)==0&&m.hp(1)==(off?30000:29810));
        if(off)check("护罩不转真",m.front(1)["cover"]==4810);
    }
    {
        auto a=duo();a.skills[0].pp=5;a.skills[1].pp=5;a.skills[2].pp=5;a.skills[4].pp=5;
        auto b=rival(100,50,30000);b.shield_bank_.add(0,5000,7,0);
        Match m(a,b);m.ctx().grant_immunity(1,ImmunityType::PINK_DAMAGE,coverage_all());
        m.play(3,P);check("1737免固定仍受2430真伤",m.hp(1)==27570);
    }
    {
        auto a=kit();a.hp=1000;a.skills[1].pp=1;a.skills[4].pp=2;
        auto b=rival();b.shield_bank_.add(0,5000,7,0);
        // 实测。无回合不进补偿。另实打「断成但害怕被免疫」。
        auto sealed=kit(100);
        sealed.shield_bank_.add(0,5000,7,0);
        Match r(a,sealed);r.play(P,1);
        r.ctx().grant_immunity(1,ImmunityType::ANOMALY,coverage_all());
        r.play(4,P);
        check("1297断成免疫吸三分之一",r.hp(0)==3000&&r.hp(1)==4000);
        Match m(a,b);m.play(4,P);
        check("1297无回合无吸取",m.hp(0)==1000&&m.hp(1)==6000);
        check("444含本招补回",pp(m,0,1)==2&&pp(m,0,4)==2);
        for(int i=0;i<5;i++)check("444对手全扣",pp(m,1,i)==b.skills[i].maxPP-1);
    }
    {
        auto a=kit();a.hp=1000;
        Match m(a,kit());m.play(P,1);m.play(4,P);
        check("1297断成功害怕不吸",m.status(1,6)&&m.hp(0)==1000);
    }
    {
        Match m(kit(),rival(200,100,30000));m.play(2,P);m.play(4,2);
        check("1981流血当轮白板",m.hp(0)==6000&&m.level(0,2)==0);
        m.play(P,2);check("1981次轮白板",m.hp(0)==6000&&m.level(0,2)==0);
        m.play(P,2);check("1981第三轮恢复",m.hp(0)<6000&&m.level(0,2)==-1);
    }
    {
        Match m(kit(),rival(200,100,30000));m.play(0,P);
        check("1594未受击也补偿",level_sum(m,1)==-6);
        m.play(P,1);check("1775下次清零",pp(m,1,1)==0);
        m.play(P,0);check("1775不清第二招",pp(m,1,0)>0);
        int a=level_sum(m,0),b=level_sum(m,1);
        m.play(P,0);check("1594三轮到期",a==level_sum(m,0)&&b==level_sum(m,1));
    }
    {
        Match m(more(150),rival(300,150,30000));
        m.play(1,0);m.play(1,0);check("1549后手下轮攻击先二",m.first()==0);
        m.play(1,0);check("1549先手未续",m.first()==1);
        m.play(0,1);check("1549属性不加速",m.first()==1);
    }
    for(bool otherDies:{false,true}){
        auto a=more();a.hp=1;auto b=rival();if(otherDies)b.hp=1;
        Match m(a,b);m.play(2,P);
        if(otherDies)m.play(-1,11);
        m.play(P,otherDies?1:0);REQUIRE(m.hp(0)==0);m.play(11,-1);
        check("1319只在自身被击败接棒",m.level(0,0)==2&&m.level(0,2)==2&&level_sum(m,0)==4);
        m.play(12,P);check("1319下一只之后无加成",level_sum(m,0)==0);
    }
    {
        auto a=more();auto own=lineup(a);own[1].hp=1;
        Match m(own,lineup(rival()));m.play(2,P);m.play(11,0);m.play(12,-1);
        check("1319队友死亡不得接棒",level_sum(m,0)==0);
    }
    {
        Match m(more(),rival());m.play(0,1);check("1348随机异常",m.status(1));
    }
    {
        Match m(more(),kit(300));m.play(P,1);m.play(0,P);m.play(1,4);
        check("1348空过断对方先制窗",m.first()==0);
        m.play(P,P);m.play(P,1);check("1348三轮后不附异常",!m.status(1));
    }
    for(int seed=92010;seed<92020;seed++){
        Match m(kit(),rival(),seed);
        m.ctx().grant_immunity(0,ImmunityType::STAT_BOOST,coverage_all());
        m.play(0,0);
        if(pp(m,1,0)==0)check("1594禁强时补偿",level_sum(m,1)==-6);
    }
    int stat=0,fear=0,up=0,down=0;
    for(int i=0;i<200;i++){
        Match a(duo(),rival(),926000+i);a.play(0,P);stat+=a.level(1,3)==-1;
        Match b(duo(),rival(),927000+i);b.play(1,P);fear+=b.status(1,6);
        Match c(kit(),rival(),928000+i);c.play(0,0);
        up+=level_sum(c,0)==6;down+=level_sum(c,1)==-6;
    }
    std::cerr<<"200次 双刃降特防="<<stat<<" 暗流害怕="<<fear<<" 伏影升="<<up<<" 降="<<down<<std::endl;
    check("5与15概率",stat>=12&&stat<=49&&fear>0&&fear<=23);
    check("1594半率",up>=68&&up<=132&&down>=68&&down<=132);
    Match m(duo(),rival());m.play(2,P);check("4高速姿态",m.level(0)==1);
    return finish();
}
