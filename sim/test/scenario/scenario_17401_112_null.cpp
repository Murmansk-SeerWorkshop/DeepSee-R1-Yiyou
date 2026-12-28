// 术语二:53、时点一览:242–256，封攻击在减伤和锁伤之后。
// 官方魂印804，高体睡神看减伤前不足300才催眠。相同局面用无封组确认本击不属于低伤。
#include "duel_68C.h"
using namespace group68c;
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    int failed = 0;
    for (int side : {0,1}) {
        for (bool seal : {false,true}) {
            Duel d(side, R"({"party":[{"petId":3237,"skills":[30133,25172,25171,30131,30134],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":3491,"skills":[29330,25811,31402,25810,31405],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,127,0,255],"natureId":4,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})",
                R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})");
            d.turn(seal ? 2 : skip);
            d.turn(skip,1);
            d.turn(swapTo(1),4);
            auto pet = d.panel(false).at("pet");
            int sleep = d.status(8);
            std::cout << "睡神方=" << side << " 不动之天=" << seal
                      << " 万碛千山→换睡神接天驳百洲禁 体力=" << d.hp(false)
                      << " 睡眠=" << sleep << " 满体=" << pet.at("maxHp") << std::endl;
            bool ok = sleep == 0 && (seal ? d.hp(false)==pet.at("maxHp") : d.hp(false)<pet.at("maxHp"));
            if (!ok) { std::cout<<"FAIL 预期原攻击非低伤，封攻只阻止最终扣血"<<std::endl; ++failed; }
        }
    }
    return failed ? 1 : 0;
}
