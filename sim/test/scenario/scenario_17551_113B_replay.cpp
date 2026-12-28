// 训练双方阵容，交换座位后重复。
// 首回合双方均从阵容入口开战。种子取自相同面板的历史模拟样本。
// 混元天尊 M2-2、M4-1、M4-2 和帝录天锋 S4。未注明时长抽 2 至 3 回合。
// 晨曦先回，行动方后吸。0 百分比抗性只用于隔离取整差异。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
const fix42::Side gammaPet{R"({"party":[{"petId":3896,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37872,33462,26810,26809,33463],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}};
const fix42::Side gaia{R"({"party":[{"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,0],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}};
const fix42::Side dilu{R"({"party":[{"petId":4903,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38392,29352,29351,38391,38393],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}};
const fix42::Side tianzun{R"({"party":[{"petId":3788,"oracle":false,"trustBar":false,"traitId":2144,"skills":[32911,26543,26542,32907,32912],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}};
int pp(const J& side,int move) {
    for(const auto& skill:side.at("pet").at("skills"))
        if(skill.at("id")==move) return skill.at("pp").get<int>();
    throw std::runtime_error("配招缺失");
}
struct Case {
    int move, response;
    std::vector<unsigned> seeds;
    int self, foe;
};
bool test(const Case& c,int side) {
    const bool window=c.move==26542, fatigue=c.move==32911 && c.foe==795;
    std::array<fix42::Side,2> teams{window || c.move==32911?tianzun:dilu,gaia};
    std::array<int,2> act{c.move,c.response};
    if(side){std::swap(teams[0],teams[1]);std::swap(act[0],act[1]);}
    const char *a=side?"player1":"player0", *b=side?"player0":"player1";
    bool ok=true, shortRoll=false, longRoll=false;
    for(unsigned seed:c.seeds) {
        LocalBattleControl ctl;
        auto id=fix42::open(ctl,teams,seed);
        auto pre=J::parse(ctl.inspect(id)->state_json);
        fix42::submit(ctl,id,act);
        auto post=J::parse(ctl.inspect(id)->state_json);
        ok &= pp(post.at(a),c.move)<pp(pre.at(a),c.move);
        if(window) ok &= pp(post.at(b),c.response)<pp(pre.at(b),c.response);
        ok &= post.at(a).at("pet").at("hp")==c.self && post.at(b).at("pet").at("hp")==c.foe;
        int remaining=0;
        for(auto& st:post.at(b).at("abnormalStates"))
            if(st.at("id")==7) remaining=st.at("remaining").get<int>();
        if(fatigue) {
            shortRoll |= remaining==1;
            longRoll |= remaining==2;
            ok &= remaining==1 || remaining==2;
        } else ok &= remaining==0;
        std::cout<<"side="<<side<<" seed="<<seed<<" move="<<c.move<<" hp="<<post[a]["pet"]["hp"]
                 <<"/"<<post[b]["pet"]["hp"]<<" pp="<<pp(post.at(a),c.move)<<" tired="<<remaining<<std::endl;
    }
    return ok && (!fatigue || (shortRoll && longRoll));
}
// 3056 会回满。命中正例另用伽玛第五，先开窗再让对方攻击，双方均须实际失血。
bool hit(int side) {
    std::array<fix42::Side,2> teams{tianzun,gammaPet};
    if(side) std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,1);
    const char *a=side?"player1":"player0", *b=side?"player0":"player1";
    auto pre=J::parse(ctl.inspect(id)->state_json);
    fix42::submit(ctl,id,{side?0:26542,side?26542:0});
    auto start=J::parse(ctl.inspect(id)->state_json);
    fix42::submit(ctl,id,{side?33463:0,side?0:33463});
    auto after=J::parse(ctl.inspect(id)->state_json);
    std::cout<<"side="<<side<<" hit 26542/33463 "<<after[a]["pet"]["hp"]<<"/"<<after[b]["pet"]["hp"]<<std::endl;
    return pp(start.at(a),26542)<pp(pre.at(a),26542) && pp(after.at(b),33463)<pp(start.at(b),33463)
        && after[a]["pet"]["hp"]<start[a]["pet"]["hp"] && after[b]["pet"]["hp"]<start[b]["pet"]["hp"];
}
}
int main() {
    if(!PetFactory::initialize_runtime_data())return 2;
    const Case cases[]={
        {26542,19368,{2,77},1184,1112}, // 3788-26542-攻-0-66
        {32911,0,{93,170,172,245,247},1184,795}, // 3788-32911-空-0-66
        {32911,0,{2,306,916,1453,1526},1184,353}, // 3788-32911-空-1-66
        {38392,0,{811,1450},1168,360}, // 4903-38392-空-1-65
        {38393,0,{811,1450},1168,338}, // 4903-38393-空-1-65
    };
    int failed=0;
    for(int side:{0,1}) {
        for(auto& c:cases) if(!test(c,side)) {
            std::cout<<"FAIL side="<<side<<" move="<<c.move<<" want="<<c.foe<<std::endl;
            ++failed;
        }
        if(!hit(side)){std::cout<<"FAIL hit "<<side<<std::endl; ++failed;}
    }
    std::cout<<"failed="<<failed<<std::endl;
    return failed?1:0;
}
