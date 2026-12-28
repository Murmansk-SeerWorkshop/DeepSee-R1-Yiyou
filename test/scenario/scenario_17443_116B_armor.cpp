#include "battle_116B.h"
using namespace b116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    Suite suite;
    const std::string team1=R"({"party":[{"petId":4496,"skills":[36546,28284,28283,36543,36547],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team2=R"({"party":[{"petId":4971,"skills":[38662,29528,29529,38663,38664],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team3=R"({"party":[{"petId":3430,"skills":[29448,31084,25650,31080,31085],"oracle":true,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team4=R"({"party":[{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team5=R"({"party":[{"petId":2987,"skills":[19102,24640,24638,19100,19103],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team6=R"({"party":[{"petId":3532,"skills":[38064,25915,25916,31615,31616],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}}]})";
    const std::string team7=R"({"party":[{"petId":4498,"skills":[36558,28289,28288,36554,36559],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team8=R"({"party":[{"petId":4600,"skills":[37093,28587,28586,37090,37094],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team9=R"({"party":[{"petId":4677,"skills":[37515,37514,37513,37512,28810],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,127,0,255],"natureId":11,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team10=R"({"party":[{"petId":4865,"skills":[38245,29252,29251,38244,38246],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team11=R"({"party":[{"petId":3291,"skills":[30380,25295,25294,30376,30381],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team12=R"({"party":[{"petId":4553,"skills":[36842,28435,28436,36846,36847],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team13=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team14=R"({"party":[{"petId":3541,"skills":[29016,31663,25940,31661,38372],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team15=R"({"party":[{"petId":4586,"skills":[37004,28535,28534,36998,37005],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team16=R"({"party":[{"petId":4288,"skills":[35441,27755,27754,35439,35442],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team17=R"({"party":[{"petId":4468,"skills":[36391,28212,28211,36386,36392],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}]})";
    const std::string team18=R"({"party":[{"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team19=R"({"party":[{"petId":4421,"skills":[36127,36130,28088,36131,36132],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team20=R"({"party":[{"petId":4902,"skills":[38389,29350,29349,38388,38390],"oracle":false,"trustBar":false,"traitId":1349,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team21=R"({"party":[{"petId":4515,"skills":[36656,36655,28335,28334,36657],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team22=R"({"party":[{"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[40512,40512,40512],"titleId":471}},{"petId":4354,"skills":[38118,27924,27923,35788,38348],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    const std::string team23=R"({"party":[{"petId":4995,"skills":[38549,29464,29463,38548,38550],"oracle":false,"trustBar":false,"traitId":2122,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}}]})";
    suite.both("术语三不可穿 1923 长相思先于洞观玄机变",68,team1,team2,
        {{28283,38664}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(38664)<g[g.size()-2].b.pp(38664);
        });
    suite.both("术语三不可穿 星域属性后挡特殊",68,team3,team4,
        {{25650,0},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[2].a.levels()[0]>0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 星域攻击后挡物理",68,team3,team5,
        {{31084,0},{0,19102}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(19102)<g[g.size()-2].b.pp(19102);
        });
    suite.both("术语三不可穿 堕落泰坦首次致死重置后下一击",68,team6,team4,
        {{0,38348},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[1].a.hp()==g[0].a.max() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1032 千万时之眸断回合",68,team7,team4,
        {{0,27923},{36559,0},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1055 郁拂消强",68,team8,team4,
        {{0,27924},{37090,0},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[1].b.levels()[0]>0 && g[2].b.levels()[0]==0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1060 星合吸强",68,team9,team4,
        {{0,27924},{37512,0},{0,35788}}, [](const Game& g){
            return g[2].a.levels()[0]>0 && g[3].a.levels()[0]>0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1060 刹那天迁吸强",68,team10,team4,
        {{0,27924},{38246,0},{0,35788}}, [](const Game& g){
            return g[2].a.levels()[0]>0 && g[3].a.levels()[0]>0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1097 亘古圣辰决未击败",68,team11,team4,
        {{30380,27923},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1115 阑珊百转解弱",68,team12,team13,
        {{0,20016},{28435,-2},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].a.levels()[4]<0 && g[g.size()-2].a.levels()[4]==0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1115 先耗首登盔再以摄魄令解弱",68,team14,team13,
        {{0,10008},{0,20016},{31663,-2},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].a.levels()[4]<0 && g[g.size()-2].a.levels()[4]==0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1115 神忏福音之章解弱",68,team15,team13,
        {{0,20016},{37004,-2},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].a.levels()[4]<0 && g[g.size()-2].a.levels()[4]==0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1115 熔钢龙痕解弱",68,team16,team13,
        {{0,20016},{35439,-2},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].a.levels()[4]<0 && g[g.size()-2].a.levels()[4]==0 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1058 群生俯首控未落",68,team17,team4,
        {{0,27923},{28211,0},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 1058 沧溟珠泪遇赵云免控",68,team18,team19,
        {{28598,0},{0,36130}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(36130)<g[g.size()-2].b.pp(36130);
        });
    suite.both("术语三不可穿 1822 自·万物定理耗PP",68,team20,team4,
        {{38390,27924},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 2012 鲲·千里击涛击败补位",68,team21,team22,
        {{36655,0},{-2,replaceSlot},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].b.hp()==0 && g.back().b.id()==4354 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    suite.both("术语三不可穿 2012 帕诺·七星阵列击败补位",68,team23,team22,
        {{38550,0},{38550,0},{38550,0},{-2,replaceSlot},{0,35788}}, [](const Game& g){
            return g.back().a.hp()>=g[g.size()-2].a.hp() && g[g.size()-3].b.hp()==0 && g.back().b.id()==4354 && g.back().b.pp(35788)<g[g.size()-2].b.pp(35788);
        });
    return suite.result();
}
