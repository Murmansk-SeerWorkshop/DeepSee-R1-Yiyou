// 实测：未消除不补，消除后异常未生效才补。
// Official inputs for the full sequence.
#include "swarm66F.h"
using namespace swarm66;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    // 来源 effect_info 2051、574、2336 和 effect_des 227/228。
    auto ji=unit(4532,{36746,28382,28383,36748,28384});
    {
        Match b(ji,rival(250,140,6000,{24707,20017,10004,36747,20011}));
        b.play(pass,0);b.play(4,pass);check(2051,"无效不自爆",6000,b.hp(0));check(2051,"刻",1,mark(b,0,227));
        check(2051,"痕",1,mark(b,1,228));
    }
    {
        Match b(ji,rival(250,140,6000,{10004,20017,20011,36747,14022}));
        b.play(pass,3);check(2136,"痕禁零威力攻击",6000,b.hp(0));check(228,"拦截后清痕",0,mark(b,1,228));
    }
    {
        Match b(ji,rival(600,140,6000,{10004,20017,20011,14022,20023}));
        b.play(4,pass);b.play(11,-1);
        b.play(0,0);check(574,"接替者首招必先",0,b.first());
        b.play(1,0);check(574,"属性招后攻击必暴",1,critical(b));
        b.play(1,0);check(574,"仅一次",0,critical(b));
    }
    {
        int loss[3]={};
        for(int n:{0,1,2}){
            auto p=unit(3532,{38064,24508,25916,31615,31616},500,240,6000,false);
            Match b(without(p,1,693),rival(250,140,6000,{20050,20017,20011,14022,10004}));
            b.play(n==2?1:pass,n>=1?0:pass);b.play(0,pass);
            // 泰坦之盔被断后，1294 无强化、无盾不再额外吸取。
            loss[n]=6000-b.hp(1);
        }
        ratio(2336,loss[0],loss[1],200);
        ratio(2336,loss[0],loss[2],300);
    }
    return finish();
}
