// 11月20日羁绊与米铃娜，官方 effect_icon 2168–2170，effect_des 489、599、600。
// 面板取自实际对战。双席，首发及后排换入。五招各用一轮，验证可见结果。
#include "add05_match.h"
using namespace add05;
namespace {
constexpr int pass=kPass;
ElfPet entry(int id,int hp=6000,int speed=500){
    BattlePetMessage v;v.pet_id=id;v.trust_bar=true;v.oracle_on=id!=4969;
    if(id==3396)v.chosen_skills_id={30894,29525,25554,16325,37363};
    if(id==3592)v.chosen_skills_id={31926,29524,26073,31928,31929};
    if(id==4969)v.chosen_skills_id={38656,29522,29523,38657,38658};
    v.numerical_base={100,100,100,100,speed,6000};
    auto a=PetFactory::create_pet(v);a.hp=hp;return a;
}
int markCount(Match& m,int s,int id){
    auto marks=m.front(s)["marks"];
    for(auto& x:marks)if(x["id"]==id)return x["count"];
    return 0;
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int id:{3396,3592,4969})for(int slot=0;slot<5;++slot){
        auto a=entry(id);auto b=sure(make_pet(2,"对手",{10004,20017,14022,20020,26081},250,100,12000));
        Match m(a,b);int before=pp(m,0,slot);
        m.play(slot,pass);
        eq(id,false,"五格实际扣费"+std::to_string(slot),before-1,pp(m,0,slot));
        if(slot==0||slot>=3)check("攻击实际损血",m.hp(1)<12000);
        if(slot==2)check("强化落地",level_sum(m,0)>0);
        if(id==3592)eq(id,false,"每招一具，吸对手1/6",5,markCount(m,0,600));
        if(id==3592&&slot==2)eq(id,false,"无损目标直接吸1/6",10000,m.hp(1));
        if(id==3396&&slot==0)check("孤傲护盾",m.front(0)["shield"]==500);
        if(id==3396&&slot==1)check("渊墟控场与全提升",m.status(1,6)&&level_sum(m,0)==6);
        if(id==3396&&slot==4)check("第五含三分之一",m.hp(1)<8000);
        if(id==4969&&slot==1)check("盛装出行后手打毒会反弹",[&]{
            m.play(pass,4);return !m.status(0,1)&&m.status(1,1);}());
    }
    for(int side:{0,1}){
        auto a=entry(3396,6000,100);auto b=rival(500,100,5000);
        auto m=side?Match(b,a):Match(a,b);
        check("潘多拉登场全降",level_sum(m,1-side)==-6);
        m.play(2,2);
        check("高血先制，成功后免降",m.first()==side&&m.level(side,2)>0);
        Match n(team(rival(),entry(3396)),lineup(rival()));
        n.play(11,pass);check("换入全降",level_sum(n,1)==-6);
    }
    {
        Match a(entry(3592,6000,100),rival(500));a.play(2,1);
        check("满血先制",a.first()==0);
        Match b(entry(3592,1200,100),rival(500));b.play(2,1);
        check("损血降先",b.first()==1);
        Match c(team(rival(),entry(3592)),lineup(rival()));
        c.play(11,pass);eq(2572,false,"后手登场补六",6,markCount(c,0,600));
    }
    {
        Match a(entry(4969,2200,100),rival(500));
        a.play(pass,pass);eq(2569,false,"未受红伤恢复",4200,a.hp(0));
        a.play(2,1);check("低血下轮加先",a.first()==0);
        Match b(entry(4969),rival(200,100,5100));b.play(pass,pass);
        check("高血束缚",b.status(1,28));
        b.play(11,pass);eq(599,false,"主动离场接替者两帽",2,markCount(b,0,599));
        b.play(10,pass);b.play(11,pass);
        eq(599,false,"两度离场到四",4,markCount(b,0,599));
    }
    {
        // effect 11 走旧通道，与 1111（腐叶栖息）分开验，现代弹控不挡旧主动毒。
        Match a(entry(4969),sure(make_pet(2,"对手",{10004,20017,14022,20020,26081},250,100,12000)));
        a.play(1,pass);a.play(pass,3);
        check("古代毒粉穿过现代弹控",a.status(0,1)&&!a.status(1,1));
    }
    {
        Match m(entry(3592,3500),rival());
        m.play(0,pass); // 破灭黄昏没有扣下只上限的效果，分离奈落转移
        check("使用后奈落恢复本人",m.hp(0)==4500);
        m.play(pass,11);
        check("下只缴付已吸点数",m.hp(1)==29000&&m.hp(0)==5500);
    }
    {
        // 883 另验，扣上限与奈落追吸都须生效，不能把二者当同一种伤害。
        Match m(entry(3592,3500),rival());m.play(3,pass);m.play(pass,11);
        check("雷袭降下只上限并追吸",m.front(1)["maxHp"]==27000&&m.hp(0)==5500);
    }
    return finish();
}
