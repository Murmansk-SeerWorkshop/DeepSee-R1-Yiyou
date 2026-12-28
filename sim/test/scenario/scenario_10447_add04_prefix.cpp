// 实测：未消除不补，消除后异常未生效才补。
// 单摘681，先让对方用谳世还生得到四轮闪避。另以无闪避对手比较窗口内暴击。
// 神灵前置由同一方顺序拿层、等保护消失后中毒再受致死，非改写运行态。
#include "add04_pairs.h"
using namespace add04;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 Bar b{25339,29507,30467,38633,38635};
 for(int i:{0,1})for(int n=1;n<=i+2;++n){
  Pair x(3311,b,681,foe());
  x.play(i,kPass);for(int j=1;j<n;++j)x.play(kPass,kPass);
  auto diff=x.delta(1);x.play(2,kPass);eq(681,false,"必暴窗及失效",n<=i+1,x.delta(1)<diff);
 }
 Bar advanced{29506,29507,38633,38634,38635};
 for(int n:{1,2,3}){
  Pair m(3311,advanced,2468,foe());
  for(int i=0;i<n;++i)m.play(i,kPass);
  for(int j=0;j<5;++j)m.play(kPass,kPass);
  // 盛凌未消到回合，不再需要消耗封属。
  m.play(kPass,1);eq(2468,false,"确有提速可清",2,m.on.level(1));m.play(4,kPass);
  eq(2468,false,"每一档均继承首招清强",0,m.on.level(1));
  eq(2468,false,"摘除时保留强化",2,m.off.level(1));
  if(n>1)eq(2468,false,"四层六层继承神圣领域",1,m.on.level(0,5)>m.off.level(0,5));
 }
 {auto target=make_pet(2,"对手",{10004,20017,28858,20050,20337},200,60000,60000);
  Pair m(3311,advanced,2603,target);
  m.play(1,kPass);
  for(int i=0;i<5;++i)m.play(kPass,kPass);
  m.play(kPass,2);eq(597,false,"重生前有毒",1,m.on.status(0,1));m.play(kPass,0);
  eq(597,false,"带层复活清毒",0,m.on.status(0,1));eq(597,false,"复活满血",9000,m.on.hp(0));
  m.play(3,4);eq(2603,false,"神灵无视先制",0,m.on.first());eq(2603,false,"摘除后对手先",1,m.off.first());}
 return finish();
}
