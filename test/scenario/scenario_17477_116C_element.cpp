// 《术语一览·六①》:13、25、161-163 和 《术语一览·六②》:52。单属性增伤早于变威力。
// 训练不配威严和叶绿，此处从官方可携带的特性和技能另组对照。只改攻击方特性。
// 2948 绿叶锋刃 606[0] 打波克尔，王哈分别出同系普通攻击、零强化的 882。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1})for(int m:{18272,19248,19230})check(s,("单属性 "+std::to_string(m)).c_str(),[&]{
    int pairs=0,more=0,equal=0,odd=0;
    for(int seed=1;seed<=32;++seed){
        int red[2]{};
        for(int on:{0,1}){
            Team t{3056};
            t.reserve=builds.at("3022");
            if(m==18272){
                t.reserve["petId"]=2948;
                t.reserve["skills"]={18272,18273,18274,18275,24531};
                t.reserve["oracle"]=false;
            }
            t.reserve["traitId"]=on?(m==18272?1337:1406):1349;
            auto g=play(s,seed,t,{12},{{-1,0},{m,0}});
            if(g.size()!=3||(m==18272&&g[1].me<=g[1].foe))continue;
            red[on]=g[2].red;
        }
        if(!red[0]||!red[1])continue;
        if(!pairs)std::cout<<red[0]<<"→"<<red[1];
        ++pairs;more+=red[1]>red[0];equal+=red[1]==red[0];odd+=red[1]%2;
    }
    std::cout<<" 配对="<<pairs<<" 增伤="<<more<<" 相同="<<equal<<" 奇数="<<odd;
    return pairs>0&&(m==19230?equal==pairs:more==pairs)&&(m!=18272||!odd);
 });
 return failures?1:0;
}
