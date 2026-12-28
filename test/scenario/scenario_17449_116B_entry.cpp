#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}},{"petId":3056,"skills":[19368,24780,24779,19366,19369],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},{"petId":2987,"skills":[19102,24640,24638,19100,19103],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4169,"skills":[34811,27454,27453,34807,34812],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":4912,"skills":[38425,29373,29372,38424,38426],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    suite.both("04:13 主动换入弑序神罗，普通攻击仍被二层裂痕免伤",68,team1,team2,
        {{0,38424},{0,38424},{-2,replaceSlot},{0,38425},{0,38425},{-3,replaceSlot},{-4,38425}}, [](const Game& g){
            return g[g.size()-2].a.id()==2987 && g.back().a.id()==4169 && std::any_of(g.back().b.value.at("marks").begin(),g.back().b.value.at("marks").end(),[](auto& z){return z.at("id")==391 && z.at("count")==2;}) && g.back().a.hp()==g.back().a.max() && g.back().b.pp(38425)<g[g.size()-2].b.pp(38425);
        });
    suite.both("04:13 主动换入弑序神罗，赴火能穿二层裂痕免伤",68,team1,team2,
        {{0,38424},{0,38424},{-2,replaceSlot},{0,38425},{0,38425},{-3,replaceSlot},{-4,38424}}, [](const Game& g){
            return g[g.size()-2].a.id()==2987 && g.back().a.id()==4169 && std::any_of(g.back().b.value.at("marks").begin(),g.back().b.value.at("marks").end(),[](auto& z){return z.at("id")==391 && z.at("count")==2;}) && g.back().a.hp()<g.back().a.max() && g.back().b.pp(38424)<g[g.size()-2].b.pp(38424);
        });
    return suite.result();
}
