// 每组同种子、同标记、同行动序列，只取消一条。本场景也覆盖反馈失败、受击首段等。
#include "add15_compare.h"
using namespace add15;
int main(){
    scenario::ScenarioBattle::fixed_anomaly_rounds = 2;   // 固定时间线
    REQUIRE(PetFactory::initialize_runtime_data());
    { auto p=unit(4355,1940,27925);Duel a(p,target()),b(without(p,1792),target());
      for(auto m:{&a,&b})m->cast(27925);
      check("无盾属性伤",300,b.hp(1)-a.hp(1));check("无盾加盾",300,a.shield(0));
      int x=a.hp(1),y=b.hp(1);a.cast(27925);b.cast(27925);
      check("有盾属性伤",150,(x-a.hp(1))-(y-b.hp(1)));check("不叠加刷新",150,a.shield(0)); }
    { auto p=unit(4355,1940,27926);auto q=unit(2,0,20012,200,30000);q.skills[1]=Skills(20002);
      Duel a(p,q),b(without(p,1359),q);
      for(auto m:{&a,&b}){m->play(pass,0);m->play(pass,1);m->cast(27926);}
      check("反馈失败解下降",1,a.level(0,0)-b.level(0,0)); }
    { auto p=unit(4355,1940,35796);auto q=unit(2,0,35796,100,30000);
      Duel a(p,q),b(without(p,855),q);a.cast(35796,0);b.cast(35796,0);
      check("反馈受击首段",3000-a.hp(0),b.hp(1)-a.hp(1)); }
    { auto p=unit(4361,2476,35828);p.hp=1499;
      Duel a(p,target()),b(without(p,645),target());a.cast(35828);b.cast(35828);
      check("低血威力翻倍",1,30000-a.hp(1)>30000-b.hp(1)); }
    { auto p=unit(4386,1963,35940,100);auto q=unit(2,0,22240,1000,30000);
      q.skills[1]=Skills(35796);Duel a(p,q),b(without(p,1817),q);
      for(auto m:{&a,&b}){m->play(pass,0);m->cast(35940);m->play(1,1);}
      check("必先压先三",0,a.first());check("仅魂印不压先三",1,b.first()); }
    { auto p=unit(4498,2098,36558,100);auto q=target(900);
      Duel a(p,q),b(without(p,1964),q);
      for(auto m:{&a,&b}){m->play(pass,0);m->play(pass,2);m->cast(36558,2);}
      check("凯旋先制生效",0,a.first());check("无1964不抢先",1,b.first()); }
    { auto p=unit(4498,2098,36556);p.hp=1800;Duel a(p,target()),b(without(p,1641),target());
      for(auto m:{&a,&b}){m->play(2,pass);m->cast(36556);}
      check("强化回血等于红伤",30000-a.hp(1),a.hp(0)-b.hp(0)); }
    { auto p=unit(4541,2142,36789);auto q=target();Duel a(p,q),b(without(p,1077),q);
      for(auto m:{&a,&b}){m->cast(36789,2);m->play(pass,2);}
      // 地王 M4-4：只用属性技能，两组均不触发 1077。
      check("未攻击不封属",0,b.level(1)-a.level(1)); }
    { auto p=unit(4541,2142,36791);auto q=unit(2,0,35829,200,30000);
      Duel a(p,q),b(without(p,1809),q);
      for(auto m:{&a,&b})m->cast(36791,0);
      check("200点罩",200,a.hp(0)-b.hp(0)); }
    { auto p=unit(4541,2142,36790,100);auto q=target(900);Duel a(p,q),b(without(p,1070),q);
      for(auto m:{&a,&b}){m->play(4,pass);m->cast(36790,0);}
      check("弱化抢先",0,a.first());check("无1070后动",1,b.first()); }
    return done();
}
