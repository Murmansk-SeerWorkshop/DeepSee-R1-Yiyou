// 条件和无条件变威力，《术语一览·六①》:23-25、50-56，《术语一览·六②》:52、76、86-87。
// 真烧伤由燔薪照日施加；换人保证受方完全一致。可观测红伤的中位数应落在对照组
// 实测范围内，反向也成立；另取固有物攻技能作阴性对照，避免把暴击误认为覆盖烧伤。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    for(auto [p,m]:std::vector<std::pair<int,int>>{{4605,37132},{4946,38536},{4677,37512},{12,10008},{4633,37300},{4912,38425}}){
        check(s,("烧伤换入 "+std::to_string(m)).c_str(),[&]{
            std::vector<int> r[2];int cured=0;
            for(int seed=1;seed<=96;++seed)for(bool fire:{false,true}){
                auto g=play(s,seed*7919,{p},{4875,3056},{{0,fire?29275:0},{m,-1}});
                if(g.size()!=3||g[1].status(2)!=fire||!g[2].red||g[1].level(0)||g[1].level(1))continue;
                r[fire].push_back(g[2].red);
                if(fire&&!g[2].status(2))++cured;
            }
            for(auto& v:r){
                std::sort(v.begin(),v.end());
                std::cout<<" 命中="<<v.size();
                if(v.size()<4)return false;
                std::cout<<" 红伤="<<v.front()<<"/"<<v[v.size()/2]<<"/"<<v.back();
            }
            int a=r[0][r[0].size()/2],b=r[1][r[1].size()/2];
            if(p==12)return b<r[0].front();
            if(p==4633||p==4912)return b>a&&a<r[1].front()&&(p!=4633||cured>0);
            return b>=r[0].front()&&b<=r[0].back()&&a>=r[1].front()&&a<=r[1].back();
        });
    }
 }
 return failures?1:0;
}
