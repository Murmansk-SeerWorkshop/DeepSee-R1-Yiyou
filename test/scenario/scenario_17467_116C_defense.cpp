// 《术语一览·六①》:49、118、161-163、189。月冕的异常由无望深空提供。
// 王哈连续两次龙子诞生取得比薇尔诗更高的特防，千秋龙威后紧接乐园。

#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    check(s,"188 沉默后换入月冕，物防生效一次并清零",[&]{
        Range base,raised;int cleared=0;
        for(int seed=81121;seed<81169;++seed)for(bool up:{false,true}){
            auto g=play(s,seed,{4717,4147},{4648},{{28941,0},{-1,up?28738:0},{34698,0}});
            if(g.size()!=4||!g[2].status(30,true)||!g[3].red)continue;
            if(up&&g[2].level(2,true)>0){
                raised.add(g[3].red);
                if(!g[3].level(2,true)&&g[3].level(3,true)>0)++cleared;
            }else if(!up)base.add(g[3].red);
        }
        base.show();raised.show();std::cout<<" 仅物防清零="<<cleared;
        return cleared>0&&raised.min()>0&&raised.min()<base.min();
    });
    check(s,"606 低血吕布满体必暴仍受本击防御强化影响",[&]{
        Range plain,raised;
        for(int seed=1;seed<=32;++seed)for(bool up:{false,true}){
            auto g=play(s,seed,{3940},{4648},{{0,up?28738:0},{33694,0}});
            if(g.size()!=3||g[1].me>=g[1].foe||g[1].me!=g[0].me)continue;
            if(up&&g[1].level(2,true)>0&&!g[2].level(2,true))raised.add(g[2].red);
            if(!up)plain.add(g[2].red);
        }
        plain.show();raised.show();
        return raised.min()>0&&raised.max()<plain.min();
    });

    // 用更高的防御做方向性反证。档位应只取面板，防御强化更高的一侧所受伤害应更小。
    check(s,"2501 龙威，特防增幅高于特攻增幅",[&]{
        Range base,higher;
        for(int seed=81121;seed<81169;++seed)for(bool up:{false,true}){
            auto g=play(s,seed,{4000},{3022},{{up?38421:0,up?24717:0},{0,up?24717:0},{0,24707},{38421,0}});
            if(g.size()!=5||g[3].me!=g[0].me||g[3].foe!=g[0].foe||g[4].level(1)!=g[3].level(1))continue;
            if(!up&&!g[3].level(1)&&!g[3].level(3,true))base.add(g[4].red);
            if(up&&g[3].level(1)>0&&g[3].level(1)<g[3].level(3,true))higher.add(g[4].red);
        }
        base.show();higher.show();
        return higher.min()>0&&higher.min()<base.min();
    });
 }
 return failures?1:0;
}
