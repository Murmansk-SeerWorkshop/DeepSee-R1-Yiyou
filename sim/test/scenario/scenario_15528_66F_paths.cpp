// 实测：未消除不补，消除后异常未生效才补。
// Official inputs for the full sequence.
#include "swarm66F.h"
using namespace swarm66;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto t=unit(3532,{31613,24508,31614,31615,31616},500,90,6000,false);
    {
        Match b(t,rival(250,140,6000,{20050,28858,20011,10004,20017}));
        b.play(pass,0);b.play(0,1);check(928,"断回合免一次",0,b.status(0,1));
        check(1120,"低伤盾",200,shield(b));
        b.play(pass,1);check(928,"第二次中毒",1,b.status(0,1));
    }
    {
        Match b(t,rival(250,140,6000,{10004,37589,20011,10031,20017}));
        b.play(3,1);check(1295,"先手反弹",1,b.status(1,6));check(1295,"先手未中控",0,b.status(0,6));
        Match y(t,rival(600,140,6000,{10004,10031,20011,10008,20017}));
        y.play(3,0);check(723,"初始后动",1,y.first());
        y.play(3,1);check(723,"先二被减三",0,y.first());
        y.play(3,1);check(723,"到期",1,y.first());
    }
    {
        auto q=rival(750,140,12000,{10004,10008,20017,37589,20011});
        Match b(t,q),a(without(t,1,693),q);b.play(1,pass);a.play(1,pass);
        for(int k=1;k<=3;++k){
            int x=b.hp(1),y=a.hp(1);
            b.play(3,1);a.play(3,1);check(481,"两轮攻击先二",k==3,b.first());
            ratio(693,y-a.hp(1),x-b.hp(1),k<=2?250:100);
        }
    }
    {
        Match b(injured(t,1000),rival());b.play(2,pass);
        check(1294,"神殇无可清除不吸取",1000,b.hp(0));
        b.play(pass,1);b.play(2,pass);check(1294,"神殇消强",0,sum(b,1));
    }
    for(int hp:{1999,2000}){
        Match b(injured(t,hp),rival());b.play(4,pass);
        check(852,"低于三分之一翻倍",hp+(hp<2000?3600:1800),b.hp(0));
    }
    {
        auto weak=unit(3532,{38064,25915,25916,31615,31616},500,15,6000,false);
        Match b(injured(weak,500),rival());b.play(0,pass);
        check(1327,"低伤附盾",2000,shield(b));
        // 38064 的 1294 没消到，不吸。仅 1327 保留一次 2000 的低伤吸取。
        check(1327,"低伤吸取一次",2500,b.hp(0));
    }
    return finish();
}
