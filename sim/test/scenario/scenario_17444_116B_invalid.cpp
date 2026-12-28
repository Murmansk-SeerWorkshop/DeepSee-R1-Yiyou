#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":3516,"skills":[38009,38008,29102,25873,38010],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4532,"skills":[36746,28382,28383,36748,28384],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":16,"ev":[0,255,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team3=R"({"party":[{"petId":4902,"skills":[38389,29350,29349,38388,38390],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team4=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4450,"skills":[36301,28167,28166,36295,36303],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team5=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}},{"petId":2987,"skills":[19102,24640,24638,19100,19103],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},{"petId":4169,"skills":[34811,27454,27453,34807,34812],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team6=R"({"party":[{"petId":4800,"skills":[38087,29150,29149,38086,38088],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team7=R"({"party":[{"petId":4169,"skills":[34811,27454,27453,34807,34812],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team8=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team9=R"({"party":[{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team10=R"({"party":[{"petId":4661,"skills":[37459,28781,28780,37458,37460],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[252,0,4,0,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team11=R"({"party":[{"petId":3237,"skills":[30133,25172,25171,30131,30134],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team12=R"({"party":[{"petId":3425,"skills":[38525,31056,25636,25635,37198],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team13=R"({"party":[{"petId":3740,"skills":[37807,37806,28972,26427,37808],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40516,40516,40516],"titleId":471}}]})";
    const std::string team14=R"({"party":[{"petId":4995,"skills":[38549,29464,29463,38548,38550],"oracle":false,"trustBar":false,"traitId":2122,"cultivate":{"ev":[0,0,254,252,0,4],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team15=R"({"party":[{"petId":4599,"skills":[37083,28583,28584,37087,37088],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,0,128,128,0,254],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team16=R"({"party":[{"petId":4706,"skills":[37835,37834,28989,28885,28886],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40516,40516,40517],"titleId":471}}]})";
    const std::string team17=R"({"party":[{"petId":3541,"skills":[29016,31663,25940,31661,38372],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40516,40516,40517],"titleId":471}},{"petId":4706,"skills":[37835,37834,28989,28885,28886],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team18=R"({"party":[{"petId":3541,"skills":[29016,31663,25940,31661,38372],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40516,40516,40517],"titleId":471}}]})";
    suite.both("03:270 反弱龙威使堕·无神无迹产生刻",68,team1,team2,
        {{0,20016},{38009,-2},{0,28384}}, [](const Game& g){
            return g[1].a.levels()[4]<0 && g[2].a.levels()[4]>0 && g[3].b.hp()>0 && g[3].b.mark(227);
        });
    suite.both("03:270 坠日贯杀反弱龙威，人律补400",68,team3,team4,
        {{0,20016},{38389,-2},{0,28166}}, [](const Game& g){
            return g[1].a.levels()[4]<0 && g[2].a.levels()[4]>0 && g[2].a.hp()-g[3].a.hp()==400;
        });
    suite.both("02:58 三裂痕登场，穿盔攻击仍封",68,team5,team6,
        {{0,38088},{-2,replaceSlot},{0,38088},{-3,replaceSlot},{0,38088},{0,38088},{-4,replaceSlot},{0,38088}}, [](const Game& g){
            return g[7].a.id()==4169 && g[7].b.mark(391) && g[8].a.hp()==g[7].a.hp() && g[8].b.pp(38088)<g[7].b.pp(38088);
        });
    suite.both("02:145 三致命印记，高速移动封效并掉血",11,team7,team8,
        {{0,20017}}, [](const Game& g){
            return g[0].b.mark(392) && g[1].b.hp()<g[0].b.hp() && g[1].b.levels()[4]==0;
        });
    suite.both("02:176 无相谛零PP强制过龙威",68,team9,team10,
        {{24707,0},{0,37460}}, [](const Game& g){
            return g[1].b.pp(37460)==0 && g[2].a.hp()<g[1].a.hp();
        });
    suite.both("02:176 无相谛不能穿明王封攻击",68,team11,team10,
        {{25171,0},{0,28781},{0,37460}}, [](const Game& g){
            return g[2].a.hp()==g[3].a.hp() && g[3].b.pp(37460)==0;
        });
    suite.both("03:100 圣元遗光阵先手攻击无效",68,team12,team8,
        {{37198,10008}}, [](const Game& g){
            return g[1].b.hp()>0 && g[1].b.hp()<g[0].b.hp() && g[1].a.hp()==g[0].a.hp();
        });
    suite.both("04:13/50 沧岚四泪后再打质点仪式不被弹伤",68,team13,team14,
        {{37807,29463},{37806,29463},{37806,29463},{0,29463},{37807,0}}, [](const Game& g){
            return g[4].b.hp()>0 && g[5].b.hp()<g[4].b.hp() && g[5].a.hp()>=g[4].a.hp();
        });
    suite.both("433/347 赫星千年、吸盔、穿盔后支援仅从零抬至350",68,team15,team16,
        {{28584,28989},{37087,0},{0,-2},{0,35788},{0,38348}}, [](const Game& g){
            return g[4].a.hp()>350 && g[4].a.hp()<g[3].a.hp() && g[4].a.hp()-g[5].a.hp()==350 && g[5].b.levels()==Json::array({1,1,1,1,1,1});
        });
    suite.both("433/347 满体支援38118",68,team15,team17,
        {{28584,0},{37087,0},{0,-2},{0,38118}}, [](const Game& g){
            return g[3].a.hp()-g[4].a.hp()==350 && g[4].b.levels()==Json::array({1,1,1,1,1,1});
        });
    suite.both("433/347 满体无援38118",68,team15,team18,
        {{28584,0},{37087,0},{0,-2},{0,38118}}, [](const Game& g){
            return g[3].a.hp()-g[4].a.hp()==0 && g[4].b.levels()==Json::array({1,1,1,1,1,1});
        });
    suite.both("433/347 满体支援38348",68,team15,team17,
        {{28584,0},{37087,0},{0,-2},{0,38348}}, [](const Game& g){
            return g[3].a.hp()-g[4].a.hp()==350 && g[4].b.levels()==Json::array({1,1,1,1,1,1});
        });
    suite.both("433/347 满体无援38348",68,team15,team18,
        {{28584,0},{37087,0},{0,-2},{0,38348}}, [](const Game& g){
            return g[3].a.hp()-g[4].a.hp()==0 && g[4].b.levels()==Json::array({1,1,1,1,1,1});
        });
    return suite.result();
}
