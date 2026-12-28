#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":2987,"skills":[19102,24640,24638,19100,19103],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":3673,"skills":[32340,26275,26274,32336,32341],"oracle":false,"trustBar":false,"traitId":2062,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team3=R"({"party":[{"petId":4765,"skills":[37906,29043,29044,37907,37908],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team4=R"({"party":[{"petId":3683,"skills":[32395,26302,26301,32393,38526],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team5=R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team6=R"({"party":[{"petId":4942,"skills":[38522,29444,29445,38523,38524],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team7=R"({"party":[{"petId":3724,"skills":[36744,28381,28380,32587,36745],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team8=R"({"party":[{"petId":4933,"skills":[38493,29426,29425,38492,38494],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team9=R"({"party":[{"petId":4421,"skills":[36127,36130,28088,36131,36132],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team10=R"({"party":[{"petId":3488,"skills":[29402,31390,25415,31388,31391],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team11=R"({"party":[{"petId":3637,"skills":[32177,26195,26194,32175,32178],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team12=R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":3673,"skills":[32340,26275,26274,32336,32341],"oracle":false,"trustBar":false,"traitId":2062,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team13=R"({"party":[{"petId":4387,"skills":[35946,27999,28000,35950,35951],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team14=R"({"party":[{"petId":3940,"skills":[33691,29135,26920,33693,33694],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team15=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4599,"skills":[37083,28583,28584,37087,37088],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,0,128,128,0,254],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    suite.both("863 虚妄幻境先动，正义天启歌后手",68,team1,team2,
        {{19103,26274},{0,32340}}, [](const Game& g){
            return g[1].b.hp()<g[0].b.hp() && g[1].b.pp(26274)<g[0].b.pp(26274) && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(32340)<g[g.size()-2].b.pp(32340);
        });
    suite.both("863 虚妄幻境先动，雷·白虹断界后手",68,team3,team2,
        {{37907,26274},{0,32340}}, [](const Game& g){
            return g[1].b.hp()<g[0].b.hp() && g[1].b.pp(26274)<g[0].b.pp(26274) && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(32340)<g[g.size()-2].b.pp(32340);
        });
    suite.both("1032 待开场异常消退后万碛千山，灵魂剥夺断回合",68,team4,team5,
        {{0,0},{0,0},{0,0},{0,27924},{32393,0},{0,35788}}, [](const Game& g){
            return g[4].b.levels()[0]>0 && g[5].b.hp()<g[4].b.hp() && g[5].a.pp(32393)<g[4].a.pp(32393) && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("1055 黎羽幻生后极度·寒魄",68,team6,team1,
        {{0,24640},{38522,0},{0,19102}}, [](const Game& g){
            return g[1].b.levels()[0]>0 && g[2].b.levels()[0]==0 && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(19102)<g[g.size()-2].b.pp(19102);
        });
    suite.both("1055 黎羽幻生后堕·决赴黑渊",68,team7,team1,
        {{0,24640},{36745,0},{0,19102}}, [](const Game& g){
            return g[1].b.levels()[0]>0 && g[2].b.levels()[0]==0 && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(19102)<g[g.size()-2].b.pp(19102);
        });
    suite.both("1058 赵云先出孤胆，至强法念免控后次轮再攻",68,team8,team9,
        {{29425,36130},{0,36130}}, [](const Game& g){
            return g[1].a.hp()<g[0].a.hp() && g[1].a.pp(29425)<g[0].a.pp(29425) && g[1].b.status(6)==0 && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(36130)<g[g.size()-2].b.pp(36130);
        });
    suite.both("1058 赵云先出孤胆，幽冥鬼甲控未落",68,team10,team9,
        {{25415,36130},{0,36130}}, [](const Game& g){
            return g[1].a.hp()<g[0].a.hp() && g[1].a.pp(25415)<g[0].a.pp(25415) && g[1].b.status(6)==0 && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(36130)<g[g.size()-2].b.pp(36130);
        });
    suite.both("1351 万碛千山破罩后换人净灵咒",68,team11,team12,
        {{26195,0},{0,27924},{0,-2},{0,32340}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[3].b.id()==3673 && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(32340)<g[g.size()-2].b.pp(32340);
        });
    suite.both("1822 禁术·契灭，黎羽幻生后无上天命剑",68,team13,team1,
        {{35951,24640},{0,19102}}, [](const Game& g){
            return g[1].b.levels()[0]>0 && g[1].b.hp()<g[0].b.hp() && g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(19102)<g[g.size()-2].b.pp(19102);
        });
    suite.both("1350 吕布反弱后无念归空净无效，下一击吸盔六项均升一级",68,team14,team15,
        {{0,10008},{0,20016},{33693,-2},{0,37087},{33691,0}}, [](const Game& g){
            return g[2].a.levels()[4]<0 && g[3].a.levels()[4]>0 && g[4].b.hp()==g[5].b.hp() && g[5].a.levels()==Json::array({1,1,1,1,2,1});
        });
    return suite.result();
}
