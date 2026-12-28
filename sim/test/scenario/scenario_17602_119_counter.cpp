// 御主反整段红伤，钺副位累计按受击时身份。实测。
// 两席都验证御主致死、钺主致死、御主非致死。检验控制出现，不钉死随机异常种类。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int s:{0,1})for(int k:{0,1,2}){
        auto p=make_pet(4950,"帝皇之戎",{38567,29467,29466,38566,38568},
                        200,150,1046,official_mark(4950,2552));
        auto a=lineup(p);
        if(k!=1)std::swap(a[0],a[1]);
        auto b=lineup(make_pet(12,"波克尔",{10033,10001,10008,20017,10037},
                               250,k==2?250:2000,30000));
        Match m(s?b:a,s?a:b);
        auto play=[&](int u,int v){m.play(s?v:u,s?u:v);};
        if(k!=1)play(11,-2);
        play(-2,0);
        if(k==0){
            result(2552,s,"1046",std::to_string(m.hp(s)));
            result(2552,s,"1",std::to_string(int(m.hp(1-s)<30000-1046)));
            result(2552,s,"1",std::to_string(int(m.status(1-s))));
        }else if(k==1){
            result(2552,s,"1046",std::to_string(m.hp(s)));
            result(2552,s,"30000",std::to_string(m.hp(1-s)));
            result(2552,s,"0",std::to_string(int(m.status(1-s))));
        }else{
            REQUIRE(m.hp(s)>0 && m.hp(s)<1046);
            result(2552,s,std::to_string(1046-m.hp(s)),std::to_string(30000-m.hp(1-s)));
        }
    }
    REQUIRE(failures==0);
}
