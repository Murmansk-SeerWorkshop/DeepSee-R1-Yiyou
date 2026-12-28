// 实测：未消除不补，消除后异常未生效才补。
// 3311 攻击后追加、先后手和时限。以实际受伤量及相同种子无受击局作对照。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
ElfPet saint(int speed=500,int skip=0){
 BattlePetMessage m;m.pet_id=3311;m.oracle_on=true;
 if(skip)m.disabled_effects.skill_effects={skip};
 m.chosen_skills_id={30467,30466,38633,38634,30469};
 m.numerical_base={10,10,100,100,speed,9000};
 return PetFactory::create_pet(m);
}
ElfPet partner(int speed=200){
 return make_pet(2,"对方",{10004,20027,20017,25339,30466},speed,300,30000);
}
}
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 {Match m(saint(),partner());m.play(kPass,0);int loss=9000-m.hp(0);
  m.play(3,kPass);eq(922,false,"保底红伤外追加一半受击",30000-180-loss/2,m.hp(1));
  Match bare(saint(500,2614),partner());bare.play(kPass,0);bare.play(3,kPass);
  // 圣光灵神篇 M4-4、L4-：按最终红伤的七成恢复，受最大体力限制。
  int raw=30000-bare.hp(1)-loss/2;
  eq(417,false,"无保底按实际红伤回血",9000-loss+raw*70/100,bare.hp(0));
  eq(417,false,"保底按180红伤回血",std::min(9000,9000-loss+180*70/100),m.hp(0));}
 {auto p=partner();p.hp=1000;Match m(saint(),p);m.play(4,1);
  eq(679,false,"首轮禁疗",1,m.hp(1)<1000);
  for(int i=1;i<=3;++i){int h=m.hp(1);m.play(kPass,1);eq(679,false,"三轮后才可恢复",i==3,m.hp(1)>h);}}
 {Match a(saint(),partner()),b(saint(100),partner());
  a.play(0,2);b.play(0,2);
  eq(30,true,"后手烽火威力更高",1,b.hp(1)<a.hp(1));}
 {Match m(saint(100),partner());m.play(2,4);
  eq(1774,false,"同为先制三盛凌追加一先出手",0,m.first());}
 {Match m(saint(),partner());m.play(2,2);eq(1756,false,"无回合属性照常",2,m.level(1));
  m.play(kPass,2);eq(1756,false,"再次强化",4,m.level(1));}
 return finish();
}
