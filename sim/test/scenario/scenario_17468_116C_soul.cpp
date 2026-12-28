// 圣光灵神（觉）篇 S3：受致死后双消，复活次轮独立乘二。
// 不换宠，避开神灵期间的双方锁切。普通红伤可奇可偶，独立翻倍后的整数必为偶数。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    for(int move:{38633,38634,38635})check(s,("922 重生乘算 "+std::to_string(move)).c_str(),[&]{
        Range red;int odd=0,control=0;
        for(int seed=1;seed<=80;++seed){
            auto g=play(s,seed,{3311},{4648},{{0,28738},{0,37381},{move,0}});
            if(g.size()!=4||g[2].me!=g[0].me||g[1].level(0,true)<=0||g[2].level(0,true)>0||!g[3].red)continue;
            red.add(g[3].red);odd+=g[3].red%2;
            if(move!=38635)control+=play(s,seed,{3311},{4648},{{move,0}}).back().red%2;
        }
        red.show();std::cout<<" 翻倍后奇数="<<odd<<" 普通奇数="<<control;
        return red.seen.size()>1&&!odd&&(move==38635||control>0);
    });
 }
 return failures?1:0;
}
