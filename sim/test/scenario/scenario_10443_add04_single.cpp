// 实测：未消除不补，消除后异常未生效才补。
// 每次只装一个第五技，分别测试两版第五的独立伤害。另取修罗的三项不同后续结果。
#include "add04_pairs.h"
using namespace add04;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 for(int fifth:{33994,38473}){
  Bar bar{27067,29412,38471,19759,fifth};
  for(bool window:{false,true}){
   const scenario::IdleCasts idle(window?1:0);   // 对手后手开窗，下一轮才还在
   Pair p(4004,bar,942,foe(),9000,7000);
   if(window)p.play(kPass,2);
   p.play(4,kPass);
   eq(942,false,"断与不断的吸取",window?-20000:0,p.delta(1));
   if(window)eq(942,false,"断成功满血",9000,p.on.hp(0));
  }
  if(fifth==33994)for(int resist:{0,35}){
   auto q=foe();q.damage_resist={0,0,resist};Pair p(4004,bar,967,q);p.play(4,kPass);
   // 967 是百分比伤害。实测：先舍去抗性减免量的小数。
   eq(967,false,"双防和200，基础70，抗性35后余46",resist?-46:-70,p.delta(1));
  }
  else for(bool poison:{false,true}){
   Pair p(4004,bar,2548,foe(),9000,7000);if(poison)p.play(kPass,3);
   p.play(4,kPass);
   if(poison)eq(2548,false,"自解毒",0,p.on.status(0,1));
   else eq(2548,false,"自身获得70",70,p.delta(0));
   eq(2548,false,"对手无异常吸70，成功自解另附70",poison?-140:-70,p.delta(1));
  }
 }
 Bar suit{29425,29426,38492,38493,38494};
 {Pair p(4933,suit,1477,foe(),9000,3000);p.play(kPass,1);p.play(4,kPass);
  eq(1477,false,"消强吸三分之一",-20000,p.delta(1));eq(1477,false,"回复封顶",9000,p.on.hp(0));}
 for(int n=1;n<=4;++n){
  Pair p(4933,suit,924,foe(),9000,3000);p.play(0,kPass);
  for(int i=1;i<n;++i)p.play(kPass,kPass);
  p.play(3,kPass);eq(924,false,"下三轮独立吸取",n<=3?-20000:0,p.delta(1));
 }
 // 时点一览 §5.1：自然扣 PP 在行动结束时，晚于本招补 PP
 {auto p=hero(4933,suit);for(auto& sk:p.skills)sk.pp=1;
  Match m(p,foe());m.play(3,kPass);auto f=m.front(0);
  for(int i=0;i<5;++i){auto s=f.at("skills")[i];eq(1821,false,"五槽各加五",std::min(6,s.at("maxPp").get<int>())-(i==3),s.at("pp").get<int>());}}
 {Pair p(4933,suit,2498,foe());p.play(4,kPass);
  eq(2498,false,"未断回合不增伤",0,p.delta(1));}
 {Pair p(3311,{29507,25338,17955,30467,30469},1065,foe(),9000,4500);
  p.play(0,kPass);eq(1065,false,"恰半血回3000",7500,p.on.hp(0));
  p.play(kPass,kPass);p.play(kPass,kPass);p.play(2,kPass);
  eq(1065,false,"第四轮仍能恢复",9000,p.on.hp(0));}
 return finish();
}
