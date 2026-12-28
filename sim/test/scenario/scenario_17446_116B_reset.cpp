#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":3291,"skills":[30380,25295,25294,30376,30381],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":3577,"skills":[31846,26032,26031,31844,31847],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":2987,"skills":[19102,24640,24638,19100,19103],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    suite.both("02:170 星皇二段穿死后重生复活，涤世逐涯可再点",5,team1,team2,
        {{24707,0},{0,28599},{24707,0},{0,28599},{24707,0},{0,28599},{24707,0},{0,28599},{-2,0},{30376,0},{30376,0},{-2,replaceSlot},{-3,0},{31847,0},{31847,0},{-1,replaceSlot},{0,28599}}, [](const Game& g){
            return g[10].b.hp()>0 && !g[11].b.hp() && g[12].b.id()==2987 && !g[15].b.hp() && g[16].b.id()==4604 && g[17].b.levels()[0]>0;
        });
    return suite.result();
}
