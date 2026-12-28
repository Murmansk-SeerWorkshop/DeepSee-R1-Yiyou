#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":3467,"skills":[31272,25745,25744,31268,31273],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":4800,"skills":[38087,29150,29149,38086,38088],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team3=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}},{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},{"petId":4169,"skills":[34811,27454,27453,34807,34812],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team4=R"({"party":[{"petId":4912,"skills":[38425,29373,29372,38424,38426],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team5=R"({"party":[{"petId":3524,"skills":[38075,38074,29142,25893,38076],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team6=R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    suite.both("04:52 无极圣武常驻穿火种",68,team1,team2,
        {{25744,0},{0,38086}}, [](const Game& g){
            return g[1].a.pp(25744)<g[0].a.pp(25744) && g[2].a.hp()<g[1].a.hp() && g[2].b.pp(38086)<g[1].b.pp(38086);
        });
    suite.both("04:13 两裂痕只免攻击伤害，无极能穿",68,team3,team2,
        {{0,38088},{-2,replaceSlot},{0,38088},{0,38088},{-3,replaceSlot},{0,38088}}, [](const Game& g){
            return g[5].a.id()==4169 && std::any_of(g[5].b.value.at("marks").begin(),g[5].b.value.at("marks").end(),[](auto& z){return z.at("id")==391 && z.at("count")==2;}) && g[6].a.hp()<g[5].a.hp() && g[6].b.pp(38088)<g[5].b.pp(38088);
        });
    suite.both("04:37 赴火穿火种后，沧溟珠泪不再反弹",68,team1,team4,
        {{25744,0},{0,38424},{0,-2},{0,28598}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[3].b.id()==4604 && g[4].a.status(5)>0 && !g[4].b.status(5);
        });
    suite.both("04:37 赴火不出手，沧溟珠泪仍反弹",68,team1,team4,
        {{25744,0},{0,0},{0,-2},{0,28598}}, [](const Game& g){
            return g[2].a.hp()==g[1].a.hp() && g[3].b.id()==4604 && !g[4].a.status(5) && g[4].b.status(5)>0;
        });
    suite.both("04:37 王·千秋稽首穿火种后，沧溟珠泪不再反弹",68,team1,team5,
        {{25744,0},{0,38076},{0,-2},{0,28598}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[3].b.id()==4604 && g[4].a.status(5)>0 && !g[4].b.status(5);
        });
    suite.both("04:37 王·千秋稽首不出手，沧溟珠泪仍反弹",68,team1,team5,
        {{25744,0},{0,0},{0,-2},{0,28598}}, [](const Game& g){
            return g[2].a.hp()==g[1].a.hp() && g[3].b.id()==4604 && !g[4].a.status(5) && g[4].b.status(5)>0;
        });
    suite.both("04:37 日月合璧只穿不断，沧溟珠泪仍反弹",68,team1,team6,
        {{25744,0},{0,35788},{0,-2},{0,28598}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[3].b.id()==4604 && !g[4].a.status(5) && g[4].b.status(5)>0;
        });
    return suite.result();
}
