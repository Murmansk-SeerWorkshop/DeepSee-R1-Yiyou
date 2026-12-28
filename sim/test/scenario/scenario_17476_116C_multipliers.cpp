// 《术语一览·六①》:161-167，圣光灵神（觉）篇 M2-2、二层圣世锋芒斩。谳世还生取得两层并施加疲惫。
// 无减伤、无套装的盖亚，独立翻倍后的整数红伤必为偶数。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int side:{0,1}){
    check(side,"609 疲惫继承",[&]{
        int odd=0;Range hits;
        for(int i=1;i<=64;++i){
            auto g=play(side,i,{3311},{3056},{{29506,0},{38635,0}});
            if(g.size()!=3||!g[1].status(7,true)||!g[2].red)continue;
            odd+=g[2].red%2;hits.add(g[2].red);
        }
        hits.show();std::cout<<" 奇数="<<odd;
        return hits.seen.size()>1&&!odd;
    });
    check(side,"606 吕布低血烧伤先减半，最终乘二",[&]{
        Range plain,burn;int odd=0;
        for(int i=1;i<=72;++i)for(bool fire:{false,true}){
            auto g=play(side,i*7919,{3940},{4875,4648},{{0,38283},{0,fire?29275:0},{33694,-1}});
            if(g.size()!=4||g[2].me>=g[0].me||g[2].me>=g[3].b["pet"]["maxHp"].get<int>()
               ||g[2].status(2)!=fire||!g[3].red)continue;
            (fire?burn:plain).add(g[3].red);
            odd+=g[3].red%2;
        }
        plain.show();burn.show();std::cout<<" 奇数="<<odd;
        return plain.min()>burn.min()&&burn.min()>0&&!odd;
    });
 }
 return failures?1:0;
}
