// 实测：未消除不补，消除后异常未生效才补。
// 共用词条的对照和失效轮。未变更原始技能行参。
#include "swarm66A.h"
using namespace a66;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 for(int id:{4649,4647,4942}){
    auto p=pet(id,id==4649?fire:id==4647?grass:ice,6000,450,240,id==4649?1035:0);
    Fight m(p,pet(4647,{37375,28734,37377,37379,37380},18000,100));m.go(1,2);
    if(id==4649)expect("fire reflect",!m.status(0,4)&&m.status(1,4));
    if(id==4647)expect("leaf reflect",!m.status(0,4)&&m.status(1,4));
    if(id==4942){
        Fight h(p,pet(4648,water,18000,100,240,12236));h.go(pass,0);h.go(1,3);expect("ice evade",h.red(0)==0);
    }
 }
 Fight g(pet(4647,{28733,37377,37378,37379,37380}),target());
 g.go(0);check("4 spdef",2,g.level(0,3));check("5 atk",-1,g.level(1,0));
 Fight b(pet(4942,{13178,21669,29445,38523,38524}),target());
 b.go(1);expect("21669 defenses",b.level(0,2)==1&&b.level(0,3)==1);
 Fight w(pet(4649,fire),target(6));w.go(1,4);
 check("fire immune",0,w.level(0,0));
 Fight f(pet(4647,{28735,10001,37378,37379,37380}),target(12,30000));
 f.go(0);check("1004 turns",200,f.fixed());
 for(int i=1;i<=3;i++){f.go(1);check("1004 turns",i<3?200:0,f.fixed());}
 int red[2]{},out[2]{},mag[2]{};
 for(int off:{0,1}){
    Fight m(pet(4647,grass,6000,450,240,off?12235:0),target(6,24000,200,1000));
    m.go(pass,0);red[off]=m.red(0);
    Fight z(pet(4942,ice,6000,450,240,off?1959:0),target());z.go(4);out[off]=z.red();
    auto p=pet(4649,{37390,28740,28741,37392,37382},6000,450,240,off?693:0);
    Fight x(p,target(12,30000));x.go(2);x.go(0);mag[off]=x.red();
 }
 expect("268 reduced",red[1]>0&&std::abs(2*red[0]-red[1])<=1);
 // 阿克希亚 M1-1，未消除成功不尝试冰封或翻倍。
 expect("1959 no window",out[1]>0&&out[0]==out[1]);
 expect("693 ratio",mag[1]>0&&std::abs(mag[0]*2-5*mag[1])<=2);
 Fight a(pet(4649,fire,6000,200),pet(6,{10004,20010,20012,10025,20002},20000,600));
 a.go(pass,2);a.go(0);a.go(4,2);check("867 priority",0,a.first());a.go(3,2);check("867 priority end",1,a.first());
 auto p=pet(4647,{37375,28734,37377,37379,37380},12000,450,240,917);p.hp=1200;
 Fight l(p,target(12,24000));l.go(2);int before=l.hp(0);l.go(0);
 check("leaf 1249 pink",l.red()+l.red()/2,l.pct());check("leaf 1249 heal",before+l.red()+240+4200,l.hp(0));
 auto e=pet(4649,{37388,37391,28741,37392,37382});
 bool ready=false;
 for(int seed=1;seed<=200&&!ready;++seed){
    Fight q(team(pet(27,{20031,10042,10061,20019,20020}),e),team(target(),target(3)),seed);
    q.go(0);q.go(11);if(!q.status(1,0))continue;
    ready=true;q.go(1);expect("657 clear",!q.status(1,0)&&q.fixed()==640);
 }
 expect("657 ready",ready);
 int special[2]{};
 for(int off:{0,1}){
    auto flame=pet(4649,{37388,37391,28741,37392,37382},6000,450,240,off?2178:0);
    Fight m(team(pet(4647,grass),flame),team(target(),target(3)));
    m.go(0);m.go(11);m.go(1);special[off]=m.red();
 }
 expect("2178 special",special[1]>0&&std::abs(special[0]*2-5*special[1])<=2);
 return done();
}
