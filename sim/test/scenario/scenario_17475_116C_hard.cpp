// 《术语一览·六①》:92，灵巢 M1-3。薇尔诗 310 档两个原配仅特性不同，先看普通招确实受坚硬影响，
// 往生虚冥叹未击败鲁斯王后，换入薇尔诗接同招，只有这一击应穿过坚硬。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1})check(s,"2108 同防换入坚硬和精神",[&]{
    int pairs=0,lower=0,same=0;
    for(int seed=1;seed<=32;++seed){
        int red[2][2]{};
        for(int hard:{0,1})for(int arm:{0,1}){
            Team foe{4648};foe.reserve=builds.at("4000");
            foe.reserve["cultivate"]["inscriptions"]={42644,42644,42644};
            foe.reserve["traitId"]=hard?1349:2146;
            auto g=play(s,seed,{4599},foe,{{arm?37088:0,0},{37087,-1}});
            if(g.size()==3&&g[1].foe>0&&(!arm||g[1].red>0))red[hard][arm]=g[2].red;
        }
        if(!red[0][0]||!red[1][0]||!red[0][1]||!red[1][1])continue;
        if(!pairs)std::cout<<" 普通="<<red[0][0]<<"/"<<red[1][0]<<" 往生后="<<red[0][1]<<"/"<<red[1][1];
        ++pairs;lower+=red[1][0]<red[0][0];same+=red[1][1]==red[0][1];
    }
    std::cout<<" 普通减伤="<<lower<<" 穿坚硬="<<same<<" 配对="<<pairs;
    return pairs>0&&pairs==lower&&pairs==same;
 });
 return failures?1:0;
}
