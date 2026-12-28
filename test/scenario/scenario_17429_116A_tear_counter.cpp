// 时点一览第19、20项，官方effect_des 284。四泪使目标无法挡伤，不取消它主动使用的克制。
// 沧岚空过时用药补体，接最后一发无盾澥宇浮岚后，双方都应掉血。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(bool counter:{false,true}){
            Game g(s,side({p4648},true),side({p3740_0_260}));
            g.turn(potion,0);
            g.turn(potion,1);
            g.turn(potion,1);
            for(int k=0;k<3;++k)g.turn(potion);
            bool wet=false;
            auto panel=Json::parse(g.view().state_json).at("storage").at("pets");
            for(auto& m:panel)
                if(m.at("name").get<std::string>().find("蚀砚之泪滴数")!=std::string::npos &&
                   m.at("value")=="4")wet=true;
            int a=g.hp(),b=g.hp(1);
            g.turn(counter?2:skip,0);
            check(wet && g.hp()>0 && g.hp()<a &&
                  (counter ? g.pp(0,2)==4 && g.hp(1)<b : g.hp(1)==b),s,
                  "四泪压制挡伤，不能压制主动克制",{counter,wet,a,g.hp(),b,g.hp(1),g.pp(0,2)});
        }
    }
    return failed?1:0;
}
