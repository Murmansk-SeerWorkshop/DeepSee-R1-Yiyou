// 47、1188、547、993。免疫后清除及无裁时秒杀分别见 10444、10437。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
ElfPet king(bool awake){
 BattlePetMessage a;a.pet_id=4004;a.oracle_on=awake;a.numerical_base={200,200,100,100,500,9000};
 a.chosen_skills_id={27066,33992,27067,29412,38473};return PetFactory::create_pet(a);
}
ElfPet foe(){return make_pet(2,"对方",{14022,15648,20017,10004,20050},200,100,60000);}
}
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 {Match m(king(true),foe());m.play(0,kPass);m.play(kPass,kPass);
  m.ctx().getPet(1).hp=60000;m.play(kPass,kPass);   // 保留原场景的满血前置，独立验免弱
  m.play(kPass,0);eq(47,false,"第四轮免弱",0,m.level(0,2));m.play(kPass,0);
  eq(47,false,"第五轮可降防",-1,m.level(0,2));}
 // 实测窗口内对方用属性技，无受攻补吸。
 {Match m(king(true),foe());m.play(0,kPass);eq(1188,false,"第一轮未受击不吸",60000,m.hp(1));
  m.play(kPass,2);eq(1188,false,"第二轮对手用属性技不吸",60000,m.hp(1));}
 {Match m(king(true),foe());m.play(0,3);m.play(kPass,3);
  eq(1188,false,"首击免后再受击令对手麻痹",1,m.status(1,0));}
 {Match m(king(true),foe());m.play(kPass,1);int h=m.hp(1);m.play(4,kPass);
  eq(547,false,"初始裁穿过免疫攻击",1,m.hp(1)<h);}
 for(int i:{2,3}){
  Match m(king(true),foe());m.play(i,kPass);for(int j=0;j<6;++j)eq(993,false,"无异常+1",1,m.level(0,j));
 }
 return finish();
}
