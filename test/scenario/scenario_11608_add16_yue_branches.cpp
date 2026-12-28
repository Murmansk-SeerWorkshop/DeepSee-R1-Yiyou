// 实测：未消除不补，消除后异常未生效才补。
// 1935/945/1974/1976/1977/1959/1978/1128/1827 各分支，双方正式动作。
#include "add16_play.h"
using namespace add16;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto p=make_pet(4510,"卫岳",{28316,28317,36613,36614,28318},300,150,6000,official_mark(4510,2107));
    auto e=make_pet(2,"对手",{28503,20017,30965,20027,10004},600,150,60000);
    for(int mask=0;mask<4;++mask){
        auto a=p;a.hp=1000;a.skills[1].pp=1;Match m(a,e);
        if(mask&1)m.play(kPass,0);
        if(mask&2)m.play(kPass,1);
        m.play(0,kPass);check("落花断回合",mask&1?6000:1000,m.hp(0));
        check("落花清强化",mask&2?5:1,pp(m,0,1));check("清速",0,m.level(1));
        check("盾",300,shield(m));
    }
    {auto a=p;a.numericalBase[NumericalPropertyIndex::SPEED]=900;Match m(a,e);m.play(0,2);check("首次反弹烧伤",1,m.status(1,2));check("未中烧伤",0,m.status(0,2));
     m.play(kPass,2);check("次数耗尽",1,m.status(0,2));}
    {Match m(p,e);m.play(kPass,0);m.play(2,kPass);check("潇断回合臣服",1,m.status(1,31));}
    {Match m(p,e);m.play(kPass,1);m.play(3,kPass);check("湘清强麻痹",1,m.status(1,0));}
    {Match m(p,e);m.play(2,kPass);// 蓓丽安特 M5-1，同一 1959 在无回合可消时不改变伤害。
     auto control=p;
     DisabledEffects off;off.skill_effects={1959};
     control.skills[2]=Skills(36613,*official_data::OfficialDataStore::instance().repository().load_monster(4510),{},off);
     // make_pet 清零了暴击。摘除版与原招保持相同暴击设置。
     control.skills[2].critical_strike_rate=p.skills[2].critical_strike_rate;
     Match n(control,e);n.play(2,kPass);
     check("潇无可断不翻倍",n.hp(1),m.hp(1));}
    for(int i:{0,1}){
        auto h=make_pet(4510,"卫岳",{36611,36612,36613,36614,28318},300,150,6000,official_mark(4510,2107));
        auto lead=enemy(600,30);
        Match m(lineup(h),team(lead,make_pet(3,"接替",{10004,20017,20027,14022,28504},600,3000,60000)));
        m.play(i,kPass);m.play(-1,11);
        m.play(kPass,kPass);
        int hp=m.hp(0),lv=m.level(1);
        m.play(kPass,i);check("击败封一次",1,i?m.level(1)==lv:m.hp(0)==hp);
        m.play(kPass,i);check("第二次解封",1,i?m.level(1)>lv:m.hp(0)<hp);
    }
    return finish();
}
