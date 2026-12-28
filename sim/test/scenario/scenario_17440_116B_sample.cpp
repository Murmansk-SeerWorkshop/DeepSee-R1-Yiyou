#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":4661,"skills":[37459,28781,28780,37458,37460],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[252,0,4,0,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team3=R"({"party":[{"petId":4554,"skills":[36856,28442,28441,36851,36857],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team4=R"({"party":[{"petId":4421,"skills":[36127,36130,28088,36131,36132],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team5=R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team6=R"({"party":[{"petId":3237,"skills":[30133,25172,25171,30131,30134],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team7=R"({"party":[{"petId":4386,"skills":[35944,27997,27996,35940,35945],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team8=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team9=R"({"party":[{"petId":4535,"skills":[36761,28391,28390,36759,36762],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team10=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,255,0],"inscriptions":[42644,42644,42644],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team11=R"({"party":[{"petId":4364,"skills":[37340,27950,27949,35842,35847],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team12=R"({"party":[{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team13=R"({"party":[{"petId":3467,"skills":[31272,25745,25744,31268,31273],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team14=R"({"party":[{"petId":4706,"skills":[37835,37834,28989,28885,28886],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team15=R"({"party":[{"petId":3541,"skills":[29016,31663,25940,31661,38372],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team16=R"({"party":[{"petId":4422,"skills":[36141,28090,28091,36146,36147],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team17=R"({"party":[{"petId":3056,"skills":[19368,24780,24779,19366,19369],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team18=R"({"party":[{"petId":4532,"skills":[36746,28382,28383,36748,28384],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":16,"ev":[0,255,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team19=R"({"party":[{"petId":4450,"skills":[36301,28167,28166,36295,36303],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team20=R"({"party":[{"petId":3022,"skills":[24717,24707,19248,19227,19230],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team21=R"({"party":[{"petId":4450,"skills":[36301,28167,28166,36295,36303],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team22=R"({"party":[{"petId":4532,"skills":[36746,28382,28383,36748,28384],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":16,"ev":[0,255,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team23=R"({"party":[{"petId":3673,"skills":[32340,26275,26274,32336,32341],"oracle":false,"trustBar":false,"traitId":2062,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team24=R"({"party":[{"petId":4355,"skills":[35796,27926,27925,35794,35797],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    suite.both("02:7 零PP例外 十玄释两次反转",68,team1,team2,
        {{28780,0},{28780,0}}, [](const Game& g){
            return g[1].a.pp(28780)==0 && g[2].a.pp(28780)==g[0].a.pp(28780) && g[2].a.pp(28780)>0;
        });
    suite.both("02:10 圣谕形态清两格",68,team3,team2,
        {{36856,0}}, [](const Game& g){
            return std::count_if(g[1].b.value.at("pet").at("skills").begin(),g[1].b.value.at("pet").at("skills").end(),[](auto& sk){return sk.at("pp")==0;})==2;
        });
    suite.both("02:32/40/136/137 赵云首轮保留红伤，天驳的束缚与未触发附伤均不生效",68,team4,team5,
        {{0,38348}}, [](const Game& g){
            return g[1].a.hp()<g[0].a.hp() && g[1].a.hp()>0 && g[1].a.status(28)==0 && g[1].b.pp(38348)<g[0].b.pp(38348);
        });
    suite.both("02:51 明王封攻 天驳无伤且不束缚",68,team6,team5,
        {{25171,0},{0,27924},{0,38348}}, [](const Game& g){
            return g[1].a.hp()>g[2].a.hp() && g[3].a.hp()==g[2].a.hp() && !g[3].a.status(28) && g[3].b.pp(38348)<g[2].b.pp(38348);
        });
    suite.both("02:65-68 笙·形影合弦 击败后补位被封攻",68,team7,team8,
        {{35945,0},{-2,replaceSlot},{0,35788}}, [](const Game& g){
            return g[g.size()-3].b.hp()==0 && g.back().b.id()==4354 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788) && g.back().a.hp()==g[g.size()-2].a.hp();
        });
    suite.both("02:65-68 诡魅幽冥诀 击败后补位被封攻",68,team9,team10,
        {{36762,0},{36762,0},{-2,replaceSlot},{0,35788}}, [](const Game& g){
            return g[g.size()-3].b.hp()==0 && g.back().b.id()==4354 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788) && g.back().a.hp()==g[g.size()-2].a.hp();
        });
    suite.both("02:65-68 星罗阑珊谱 击败后补位被封攻",68,team11,team8,
        {{37340,0},{37340,0},{-2,replaceSlot},{0,35788}}, [](const Game& g){
            return g[g.size()-3].b.hp()==0 && g.back().b.id()==4354 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788) && g.back().a.hp()==g[g.size()-2].a.hp();
        });
    suite.both("02:69/71/73 缭乱 吸强后不被反转或扣血",68,team11,team5,
        {{0,27924},{35842,0},{0,35788}}, [](const Game& g){
            return g[1].b.levels()[0]>0 && g[2].a.levels()[0]>0 && g[2].b.levels()[0]==0 && g.back().a.levels()[0]>0 && g.back().a.hp()>=g[2].a.hp() && g.back().b.pp(35788)<g[2].b.pp(35788);
        });
    suite.both("02:69/71/73 溯洄 吸强后不被反转或扣血",68,team12,team5,
        {{0,27924},{37110,0},{0,35788}}, [](const Game& g){
            return g[1].b.levels()[0]>0 && g[2].a.levels()[0]>0 && g[2].b.levels()[0]==0 && g.back().a.levels()[0]>0 && g.back().a.hp()>=g[2].a.hp() && g.back().b.pp(35788)<g[2].b.pp(35788);
        });
    suite.both("03:9/21/23 火种不挡高速移动，只挡一次电光火石",68,team13,team2,
        {{25744,0},{0,20017},{0,10008},{0,10008}}, [](const Game& g){
            return g[2].b.levels()[4]==2 && g[3].a.hp()==g[2].a.hp() && g[4].a.hp()<g[3].a.hp() && g[4].b.pp(10008)<g[3].b.pp(10008);
        });
    suite.both("03:32 赫星千年拦攻麻痹",68,team14,team2,
        {{28989,0},{0,10008},{0,10008}}, [](const Game& g){
            return g[2].b.pp(10008)<g[1].b.pp(10008) && g[2].a.hp()==g[1].a.hp() && g[2].b.status(0)>0;
        });
    suite.both("03:201/215 静默只触发无效沉默",68,team15,team16,
        {{0,36141}}, [](const Game& g){
            return g[1].a.status(30)>0 && g[1].b.hp()==g[0].b.hp();
        });
    suite.both("03:245/251 圣甲气魄下第五不自爆，仍有刻",68,team17,team18,
        {{24779,0},{0,28384}}, [](const Game& g){
            return g[2].b.hp()>0 && !g[1].b.mark(227) && g[2].b.mark(227);
        });
    suite.both("03:250 人律再书封属补偿疲惫",68,team17,team19,
        {{24779,0},{0,28166}}, [](const Game& g){
            return g[2].a.status(7)>0 && g[2].a.hp()<g[1].a.hp();
        });
    suite.both("03:303 千秋龙威下人律再书补400真伤",68,team20,team21,
        {{24707,0},{0,28166}}, [](const Game& g){
            return g[1].a.hp()-g[2].a.hp()==400 && g[2].b.pp(28166)<g[1].b.pp(28166);
        });
    suite.both("03:297/299 非指定先制不耗，电光火石先制命中只挡一次",68,team22,team2,
        {{28382,0},{0,20017},{0,10008},{0,10008}}, [](const Game& g){
            return g[2].b.levels()[4]>g[1].b.levels()[4] && g[3].a.hp()==g[2].a.hp() && g[3].b.pp(10008)<g[2].b.pp(10008) && g[4].a.hp()<g[3].a.hp();
        });
    suite.both("04:19 净灵咒穿火种",68,team13,team23,
        {{25744,0},{0,32340}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[2].b.pp(32340)<g[1].b.pp(32340);
        });
    suite.both("04:22-23 终末先出手穿火种",68,team13,team24,
        {{25744,0},{0,35796}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[2].b.pp(35796)<g[1].b.pp(35796);
        });
    suite.both("03:219 圣甲气魄封属不挡日月合璧",68,team17,team5,
        {{24779,0},{0,35788}}, [](const Game& g){
            return g[2].a.hp()<g[1].a.hp() && g[2].b.pp(35788)<g[1].b.pp(35788);
        });
    return suite.result();
}
