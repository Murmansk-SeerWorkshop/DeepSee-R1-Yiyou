// 《术语一览·六①》:23、24。鲁斯王必暴连击打同一对手，强化与否只看相同段数的实战红伤。
// 月冕在对方已有强化时点乱宵悬，先清保护再使变威力按无防御加成结算。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    check(s,"1172 暴击先破防再重算",[&]{
        Range base,up;int cleared=0;
        for(int i=1;i<=128;++i)for(bool boost:{false,true}){
            auto g=play(s,i*7919,{4648},{4648},{{0,boost?28738:0},{37381,0}});
            if(g.size()!=3||!g[2].red||g[2].hits!=5)continue;
            if(boost&&g[1].level(2,true)>0){
                up.add(g[2].red);
                if(!g[2].level(2,true)&&g[2].level(3,true)>0)++cleared;
            }else if(!boost)base.add(g[2].red);
        }
        base.show();up.show();std::cout<<" 仅物防清零="<<cleared;
        for(int n:base.seen)if(up.seen.count(n)&&cleared)return true;
        return false;
    });
    check(s,"539 清强后击中原先有防御强化的目标",[&]{
        Range base,up;
        for(int i=1;i<=32;++i)for(bool boost:{false,true}){
            auto g=play(s,i*7919,{4147},{4648},{{0,boost?28738:0},{37963,0}});
            if(g.size()!=3||!g[2].red)continue;
            if(boost&&g[1].level(2,true)>0&&!g[2].level(2,true))up.add(g[2].red);
            if(!boost)base.add(g[2].red);
        }
        base.show();up.show();
        return base.min()>0&&up.min()>base.min();
    });
 }
 return failures?1:0;
}
