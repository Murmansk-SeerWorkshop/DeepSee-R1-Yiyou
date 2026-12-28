// 官库 2176 / 605–607 / 2635–2639 / 2653–2655。
// 532 等量按实回，依据 Fight Lab 芳馨·茉蕊儿(觉) 实测。两席对打。
#include "add05_match.h"
using namespace add05;
namespace {
ElfPet actor(int hp=6000,int speed=500){
    // 直接由培养入口创建。scenario::make_pet 会把所有技能暴击率置零，包括第五的 16/16。
    BattlePetMessage v;
    v.pet_id=3994;v.oracle_on=true;v.trust_bar=true;
    v.chosen_skills_id={38676,29539,27048,38677,38678};
    v.numerical_base={100,100,100,100,speed,6000};
    auto a=PetFactory::create_pet(v);a.hp=hp;return a;
}
int layer(Match& m,int side,int id){
    auto list=m.front(side).at("marks");
    for(auto entry:list)if(entry["id"]==id)return entry.at("count");
    return 0;
}
constexpr int skip=kPass;
void turns(int side){
    auto a=actor(),b=rival();
    auto m=side?Match(b,a):Match(a,b);
    auto play=[&](int x,int y){m.play(side?y:x,side?x:y);};
    eq(605,side,"开场",1,layer(m,side,605));
    for(int i=1;i<=6;++i){
        play(11,skip);play(10,skip);
        eq(605,side,"换上累积到六",std::min(i+1,6),layer(m,side,605));
        if(i==2){
            play(skip,11);play(skip,10);
            eq(606,side,"三雷给离场者两罚",2,layer(m,1-side,606));
        }
    }
    play(skip,11);play(skip,10);
    eq(606,side,"六雷与旧罚合计不超三",3,layer(m,1-side,606));
    play(0,1);
    check("斥空先手与百分伤",m.first()==side&&m.hp(1-side)<4200);
    int before=m.level(1-side);
    play(1,1);
    eq(2655,side,"上次含雷，彻霄封属性",before,m.level(1-side));
    play(4,skip);
    eq(2639,side,"三来源第五清除三罚",0,layer(m,1-side,606));
}
int hit(int hp,int speed,int slot){
    Match m(actor(hp,speed),rival(300,100,30000));
    m.play(slot,1);check("实际出手顺序",m.first()==(speed>300?0:1));
    return 30000-m.hp(1);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int side:{0,1})turns(side);
    for(int speed:{100,500}){
        int half=hit(3000,speed,3),upper=hit(3001,speed,3),low=hit(2999,speed,3);
        std::cerr<<"先后与半血 "<<speed<<" "<<half<<" "<<upper<<" "<<low<<std::endl;
        check("高血档60%与先手120%",speed==100?upper>half*15/10&&upper<half*17/10:upper>half*21/10&&upper<half*23/10);
        eq(2579,speed==100,"低血档按当前已损失体力附伤",speed==100?1800:3601,low-half);
    }
    check("第五自带致命来源，后手仍翻倍",hit(3001,100,4)>2*hit(3000,100,4));
    {
        Match m(actor(6000,100),rival(400));m.play(3,1);
        check("上限等于余血无加先",m.first()==1);
        Match lower(actor(6000,100),rival(400,100,5999));lower.play(3,1);
        check("尘缨涣灭+1",lower.first()==0);
    }
    for(int hp:{6000,5200,2400}){
        Match m(actor(hp),rival());m.play(2,skip);
        eq(893,false,"坠霆强化",hp==6000?12:6,level_sum(m,0));
        eq(532,false,"恢复本人",hp==2400?4400:6000,m.hp(0));
        eq(532,false,"等量扣对方",hp==6000?6000:hp==5200?5200:4000,m.hp(1));
    }
    {
        auto a=actor(2100,100);
        // 禁回由 37094 直接施加，实际红伤以第一手结束时的客户端血量为准。
        auto lock=build(4600,2197,{37093,28587,28586,37090,37094},500);
        Match m(a,lock);m.play(skip,4);
        int hp=m.hp(0),foe=m.hp(1);m.play(2,skip);
        check("禁疗后无回复无等量伤害",hp>0&&m.hp(0)==hp&&m.hp(1)==foe);
    }
    {
        auto a=actor();a.skills[0].pp=1;
        auto b=build(4600,2197,{37093,28587,28586,37090,37094},300);
        Match m(a,b);m.play(skip,1);m.play(4,skip);
        check("断成先三补满第五自扣",pp(m,0,0)==20&&pp(m,0,4)==4);
        Match plain(a,rival());plain.play(4,skip);
        check("无可断不补",pp(plain,0,0)==1);
    }
    {
        Match m(actor(),rival(200,100,30000));m.play(3,skip);
        int one=30000-m.hp(1);m.play(3,skip);
        check("登场暴击仅一次",one>(30000-one-m.hp(1))*3/2);
    }
    return finish();
}
