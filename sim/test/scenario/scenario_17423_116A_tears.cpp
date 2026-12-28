// 沧岚篇155–166和时点一览272，四泪时不能再挡伤、反弹或转体。
// 对手从满体空过出招，使用无盾的王·澥宇浮岚，无另附百分比伤害的第五干扰。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}) {
        for(auto body:{p4643,p3940,p4995}) {
            Game d(s,side({body},true),side({p3740_0_260}));
            d.turn(potion,0);
            d.turn(potion,1);
            d.turn(potion,1);
            for(int n=0;n<3;++n)d.turn(potion);
            int who=d.pet().at("id");
            int slot=who==3940?1:2;
            d.turn(slot);
            auto marks=Json::parse(d.view().state_json).at("storage").at("pets");
            bool four=false;
            for(auto& m:marks)
                if(m.at("name").get<std::string>().find("蚀砚之泪滴数")!=std::string::npos &&
                   m.at("value")=="4") four=true;
            int before=d.hp();
            d.turn(skip,0);
            check(four && before>0 && d.hp()<before && d.hp(1)==d.full(1),
                  s,"四泪后澥宇浮岚穿伤转体或挡伤反弹",{who,four,before,d.hp(),d.hp(1)});
        }
    }
    return failed?1:0;
}
