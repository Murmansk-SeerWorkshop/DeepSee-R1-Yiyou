// 《术语一览·六①》:161–163。606[1] 严格低于才在普通攻击结算后乘二。对照取同种子持平局的扣血。
// 保留原场景三个相差一血的起点、非满体限制、39种取值检查和两个端点要求。
#include "swarm76.h"
using namespace s76;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto hit=[](int gap,int seed){
        auto l=make_pet(3940,"吕布",{33691,29135,26920,33693,33694},450,500,12000,official_mark(3940,1578));
        auto f=target();f.hp=8000;l.hp=f.hp+gap;
        Match m(l,f,seed);
        REQUIRE(m.hp(0)-m.hp(1)==gap);
        int loss=strike(m,4);
        REQUIRE(m.front(0).at("skills").at(4).at("power")==160);
        return loss;
    };
    Bounds range(160,500);
    for(int seed=1;seed<=512 && !range.done();++seed){
        const int base=hit(0,seed),less=hit(-1,seed),more=hit(1,seed);
        std::cerr<<"606 seed="<<seed<<" 低/等/高="<<less<<"/"<<base<<"/"<<more<<std::endl;
        REQUIRE(base>0 && less==2*base && more==base);
        range.see(seed,base);
    }
    range.report("606 对照");
    return finish();
}
