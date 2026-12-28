// 《术语一览·六②》:74，2432、2340 先关共振器，转移沸涌或切到无异常的同一目标。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    check(s,"2204 第五关共振器再出宕式调和律",[&]{
        Range plain,abnormal;int boosted=0;
        auto blocked=play(s,1,{4816},{3056},{{38084,0}});
        for(int i=1;i<=36;++i){
            auto a=play(s,i,{4816},{4648,3056},{{38085,0},{38084,-1}});
            auto b=play(s,i,{4816},{3056},{{38085,0},{38084,0}});
            Team eve{4816};eve.dawn=true;
            auto c=play(s,i,eve,{4648,3056},{{38085,0},{38084,-1}});
            if(a.size()==3&&a[2].red){
                plain.add(a[2].red);
                if(c.size()==3&&c[2].red>a[2].red)++boosted;
            }
            if(b.size()==3&&b[1].status(36,true))abnormal.add(b[2].red);
        }
        plain.show();abnormal.show();std::cout<<" 晨曦增加="<<boosted<<" 共振时="<<blocked.back().red;
        return !blocked.back().red&&plain.min()>0&&abnormal.min()>plain.min()&&boosted>0;
    });
 }
 return failures?1:0;
}
