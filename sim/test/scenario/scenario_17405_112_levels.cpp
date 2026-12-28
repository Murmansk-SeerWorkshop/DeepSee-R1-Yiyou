// 术语八19、28、33、41；stage-pipeline.mjs:138–140,259–262 先累加再限制到±6。
// 官方20016吹飞速度-1，20017高速移动速度+2。训练名单波克尔镜像，逐轮看面板。
#include "duel_68C.h"
using namespace group68c;
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    const char* team = R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    int failed=0;
    for(int side : {0,1}) {
        Duel d(side,team,team);
        auto check=[&](int mine,int other,int expected){
            d.turn(mine,other);
            auto levels=d.panel(false).at("pet").at("levels");
            bool ok=levels==Json::array({0,0,0,0,expected,0});
            std::cout<<(ok?"OK ":"FAIL ")<<"波克尔方="<<side<<" 槽="<<mine<<"/"<<other
                     <<" 速度预期="<<expected<<" 实际="<<levels<<std::endl;
            failed+=!ok;
        };
        for (int stage : {2,4,6}) check(2,skip,stage);
        check(skip,1,5);
        check(2,skip,6);
        check(2,skip,6);
        Duel low(side,team,team);
        for (int stage : {-1,-2,-3,-4,-5,-6,-6}) {
            low.turn(skip,1);
            int value=low.panel(false).at("pet").at("levels").at(4);
            std::cout<<(value==stage?"OK ":"FAIL ")<<"吹飞方="<<1-side<<" 速度预期="
                     <<stage<<" 实际="<<value<<std::endl;
            failed+=value!=stage;
        }
    }
    return failed?1:0;
}
