// 实测：未消除不补，消除后异常未生效才补。
// 2539、554 与修罗技能的成功、未触发、到期回合；动作均经 submit_operation。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
ElfPet suit(int atk=300,int spa=400){
    BattlePetMessage m;m.pet_id=4933;m.chosen_skills_id={29425,29426,38492,38493,38494};
    m.numerical_base={atk,spa,100,100,200,9000};
    return PetFactory::create_pet(m);
}
ElfPet enemy(int speed=500){
    return make_pet(2,"对方",{20050,10004,20017,30466,14022},speed,600,60000);
}
}
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 {Match m(suit(),enemy());m.play(kPass,2);m.play(2,kPass);
  eq(1471,false,"消强",0,m.level(1));eq(1471,false,"成功附害怕",1,m.status(1,6));}
 {auto p=suit();p.hp=3000;Match m(p,enemy());m.play(2,kPass);
  eq(1471,false,"没消到不回复",3000,m.hp(0));}
 {Match m(suit(),enemy());m.play(kPass,4);m.play(3,2);
  eq(881,false,"弱化抢先",0,m.first());eq(835,false,"反转防御",1,m.level(0,2));}
 {Match m(suit(),enemy());m.play(kPass,2);m.play(3,kPass);
  eq(1771,true,"对方正速度转负",-2,m.level(1));}
 {Match m(suit(),enemy());m.play(4,2);eq(1477,true,"消除对方强化",0,m.level(1));
  eq(1477,true,"吸取对方三分之一",1,m.hp(1)<40000);
  for(int i=1;i<=3;++i){m.play(3,1);eq(820,false,"下两轮先制到期",i<=2?0:1,m.first());}}
 {auto p=enemy();p.skills[0].pp=2;Match m(suit(),p);m.play(2,3);
  eq(2302,false,"对方一个低PP时超过同先制",0,m.first());}
 {Match m(suit(),enemy());m.play(2,3);eq(2302,true,"没有低PP按速度",1,m.first());}
 {Match m(suit(),enemy());m.play(0,0);m.play(kPass,2);
  eq(936,true,"免疫疲惫则封属",0,m.level(1));m.play(kPass,2);eq(936,true,"后手第二轮",0,m.level(1));
  m.play(kPass,2);eq(936,true,"到期恢复",2,m.level(1));}
 {Match m(suit(),enemy());m.play(0,0);int h=m.hp(0);m.play(kPass,1);
  eq(1058,true,"免疫害怕则封攻",h,m.hp(0));m.play(kPass,1);eq(1058,true,"到期",1,m.hp(0)<h);}
 {auto p=suit();p.hp=1000;Match m(p,enemy());m.play(1,kPass);
  eq(1855,false,"使用当轮回一半",5500,m.hp(0));m.play(3,kPass);
  eq(1855,false,"第二轮继续回满",9000,m.hp(0));}
 {Match m(suit(),enemy());m.play(kPass,1);int h=m.hp(1);m.play(3,kPass);int first=h-m.hp(1);
  h=m.hp(1);m.play(3,kPass);int second=h-m.hp(1);
  eq(554,false,"邪气第一次额外固伤",1,first>second);}
 return finish();
}
