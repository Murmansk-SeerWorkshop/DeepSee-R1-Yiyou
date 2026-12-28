// 术语三:255–260、303，官方884对下次任意技能生效，699只无视攻击免疫。
// 龙威后分别走高速移动和穿盔的日月合璧，重复同招检查只拦一次。
#include "duel_68C.h"
using namespace group68c;
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    const char* king=R"({"party":[{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    int failed=0;
    for(int side : {0,1}) {
        Duel attr(side,king,R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})");
        attr.turn(1);
        attr.turn(skip,2);
        int first=attr.panel().at("pet").at("levels").at(4);
        attr.turn(skip,2);
        int next=attr.panel().at("pet").at("levels").at(4);
        Duel hit(side,king,R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})");
        hit.turn(1);
        int initial=hit.hp(false);
        hit.turn(skip,3);
        int blocked=hit.hp(false);
        hit.turn(skip,3);
        int dealt=hit.hp(false);
        bool ok=first==0 && next==2 && initial==blocked && dealt<blocked;
        std::cout<<(ok?"OK ":"FAIL ")<<"王哈方="<<side<<" 高速移动="<<first<<"→"<<next
                 <<" 日月合璧="<<initial<<"→"<<blocked<<"→"<<dealt<<std::endl;
        failed+=!ok;
    }
    return failed?1:0;
}
