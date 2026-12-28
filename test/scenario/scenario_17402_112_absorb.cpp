// 规则依据：官方 433、343/347 穿盔后仍有 350 保底，双席操作记录。
// 术语三:11、索杰德尔篇:157、官方2006。无念归空净撞盔产生吸盔，
// 日月合璧穿过它，不得提前消费；下一发普通攻击应被免疫且攻击方六项+1。
#include "duel_68C.h"
using namespace group68c;
int main(){
    if (!PetFactory::initialize_runtime_data()) return 2;
    int failed = 0;
    for (int side : {0,1}) {
        Duel d(side, R"({"party":[{"petId":4599,"skills":[37083,28583,28584,37087,37088],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,0,128,128,0,254],"inscriptions":[42644,42644,42644],"titleId":471}}]})",
            R"({"party":[{"petId":4706,"skills":[37835,37834,28989,28885,28886],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40516,40516,40517],"titleId":471}}]})");
        d.turn(2,2);
        d.turn(3);
        d.turn(skip,swapTo(1));
        int initial=d.hp(false);
        std::cout<<"换前后体力 "<<initial<<std::endl;
        d.turn(skip,3);
        int pierced=d.hp(false);
        std::cout<<"穿后 "<<pierced<<std::endl;
        auto before=d.panel().at("pet").at("levels");
        d.turn(skip,4);
        auto after=d.panel().at("pet").at("levels");
        bool ok=initial==1084 && pierced==358 && d.hp(false)==8 && after.at(0)>before.at(0);
        std::cout<<(ok?"OK ":"FAIL ")<<"索杰德尔方="<<side<<" 体力="<<initial<<"→"<<pierced<<"→"
                 <<d.hp(false)<<" 萨特等级="<<before<<"→"<<after<<std::endl;
        failed+=!ok;
    }
    return failed?1:0;
}
