// 2142 在敌方攻后降速，在未击败时按弱化施加害怕。控制 PP、回合类、无弱化三种开局。
#include "add15_compare.h"
using namespace add15;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    { Duel m(unit(4541,2142,10004),unit(4541,2142,10004,200));
      m.play(0,0);check("镜像我方", -2,m.level(0));check("镜像对手",-2,m.level(1)); }
    { Duel m(unit(4541,2142,36788),unit(2,0,22240,200,30000));
      m.play(pass,0);m.play(pass,pass);for(int i=0;i<6;i++)check("有回合强化",1,m.level(0,i)); }
    { auto t=lineup(target(200,150,60));t[1]=unit(3,0,10004,200,30000);
      Duel m(lineup(unit(4541,2142,36788)),t);m.cast(36788);if(!m.hp(1))m.play(-1,11);
      m.play(pass,0);check("挡首击",3000,m.hp(0));m.play(pass,12);m.play(pass,1);
      check("换攻方已耗抵挡",1,m.hp(0)<3000); }
    { auto p=unit(4541,2142,28406);Duel m(p,target());m.cast(28406,0);
      check("防御",-2,m.level(1,2));check("特防",-2,m.level(1,3));check("命中",-2,m.level(1,5));
      check("特攻只降一次",-1,m.level(1,1)); }
    { auto p=unit(4541,2142,28407,100);Duel m(p,target(2000,150,30000));m.cast(28407,3);
      for(int i=0;i<4;i++){m.play(1,3);check("后手602",-std::min(i+1,3),m.level(1,3));check("先制",i<2?0:1,m.first());} }
    { auto p=unit(4541,2142,36789);Duel m(p,target());m.cast(36789,2);
      // 地王 M4-4：属性技不进入 1077，两轮高速移动均生效。
      m.play(pass,2);check("未攻击不封属性",4,m.level(1)); }
    { auto p=unit(4541,2142,28407,500,6000);p.hp=1000;auto q=target(200,150,3000);
      q.damage_resist.percent_pct=30;Duel m(p,q);m.cast(28407);
      check("比例抗性",2300,m.hp(1));check("低血恢复双倍",3000,m.hp(0)); }   // 应吸 1000 翻倍，抗性只减对手掉血
    { auto p=unit(4541,2142,36791);Duel m(p,target());m.cast(36791);
      m.play(pass,11);check("锁切",2,m.front(1)["id"]);if(m.front(1)["id"]==2)m.play(-1,pass);
      m.play(pass,11);check("到期",3,m.front(1)["id"]); }
    return done();
}
