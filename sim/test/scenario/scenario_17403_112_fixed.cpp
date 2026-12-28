// 圣甲·盖亚篇 L60，术语七 L51–52。圣甲气魄第二轮续伤过35%固定抗为98。
// 用霸威冠宇隔离首轮的894吸体。对手高速移动被封，不能升级。
#include "duel_68C.h"
using namespace group68c;
int main(){
    if (!PetFactory::initialize_runtime_data()) return 2;
    int failed=0;
    for(int side:{0,1}){
        Duel d(side, R"({"party":[{"petId":3056,"skills":[19368,24780,24779,19366,19369],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})",
            R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"damage":[35,35,35]}}}]})");
        d.turn(2);
        int start=d.hp();
        auto before=d.panel().at("pet").at("levels");
        d.turn(1,2);
        auto after=d.panel().at("pet").at("levels");
        bool ok=start-d.hp()==98 && before==after;
        std::cout<<(ok?"OK ":"FAIL ")<<"盖亚方="<<side<<" 续伤="<<start-d.hp()
                 <<" 预期98，波克尔等级="<<before<<"→"<<after<<std::endl;
        failed+=!ok;
    }
    return failed?1:0;
}
