// 星皇篇 39/181、炎兽魂印，《术语一览·六②》:93-95。只改变对手后排是否有上古炎兽。
// 星皇长期免弱，王哈用千秋龙威免弱。二者会被视为烧伤而无真实烧伤图标。
// 亘古圣辰决只封属，正常攻击战报的红伤以外，盖亚掉的血就是星皇之怒。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    check(s,"903 虚拟烧伤只减首段",[&]{
        Range mainHit[2],extra[2];int pairs=0,same=0;
        for(int seed=1;seed<=96;++seed){
            int tail[2]{};
            for(bool fire:{false,true}){
                auto g=play(s,seed*7919,{3291},fire?Team{3056,4875}:Team{3056,12},{{30380,0}});
                const auto& x=g.back();
                if(x.red<=0||x.foe<=0)continue;
                mainHit[fire].add(x.red);
                tail[fire]=g.front().foe-x.foe-x.red;
                extra[fire].add(tail[fire]);
            }
            if(tail[0]>0&&tail[1]>0){++pairs;same+=tail[0]==tail[1];}
        }
        for(int i:{0,1}){std::cout<<" 首段";mainHit[i].show();std::cout<<" 追加";extra[i].show();}
        std::cout<<" 追加相同="<<same<<"/"<<pairs;
        return mainHit[1].min()>0&&mainHit[1].min()<mainHit[0].min()&&pairs>0&&pairs==same;
    });
    check(s,"882 王哈免弱，无强化仍重算",[&]{
        int pairs=0,same=0;
        for(int seed=1;seed<=32;++seed){
            auto a=play(s,seed,{3022},{3056,12},{{24707,0},{19230,0}});
            auto b=play(s,seed,{3022},{3056,4875},{{24707,0},{19230,0}});
            if(a.size()!=3||b.size()!=3||!a[2].red||!b[2].red||a[1].level(0)||b[1].level(0))continue;
            if(!pairs)std::cout<<a[2].red<<"→"<<b[2].red;
            ++pairs;same+=a[2].red==b[2].red;
        }
        std::cout<<" 相同="<<same<<"/"<<pairs;
        return pairs>0&&pairs==same;
    });
 }
 return failures?1:0;
}
