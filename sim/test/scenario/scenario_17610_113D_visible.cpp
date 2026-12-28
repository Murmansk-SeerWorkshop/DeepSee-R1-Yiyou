// 原配招经阵容入口提交，两边轮流操作，只读双方可见 HP、异常、PP。
// 1188：实测窗口内对方用属性技，无回吸。格劳瑞篇 M5-3、
// 对手未攻击时不吸。攻击未中按 attackMiss，免疫/反弹阻止落地仍按 319 补偿。
// 2532：按新裁定，546 使用攻击后消耗。时点一览，行动后早于死亡结算①。
// 2590：柯尔霍德篇 M1-3。先结算晨曦受击回血再吸，双方只去掉百分比抗性，
// 取 参考模拟器 同配置 38553 空0 的原始血量，遍历原生随机覆盖该浮动。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
struct Config {int move;const char* build;};
const Config cases[]={
    {0,R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {27066,R"({"petId":4004,"oracle":false,"trustBar":true,"traitId":1349,"skills":[38471,29412,38472,27066,38473],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {26031,R"({"petId":3577,"oracle":false,"trustBar":false,"traitId":2144,"skills":[31846,26032,26031,31844,31847],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {26194,R"({"petId":3637,"oracle":false,"trustBar":false,"traitId":2144,"skills":[32177,26195,26194,32175,32178],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {26922,R"({"petId":3941,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37240,37239,28668,26922,37241],"cultivate":{"ev":[0,0,64,64,128,254],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {38472,R"({"petId":4004,"oracle":false,"trustBar":true,"traitId":1349,"skills":[38471,29412,38472,27066,38473],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
    {38553,R"({"petId":3432,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38552,38551,29465,25652,38553],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})"},
};
J battle(const Config& c,int s,unsigned seed,int reply,bool off=false){
    J me=J::parse(c.build), foe=J::parse(cases[0].build);
    if(off)me["disabledEffects"]["skillEffects"]=J::array({1188});
    if(c.move==38553)for(auto p:{&me,&foe})(*p)["cultivate"]["resist"]["damage"][2]=0;
    auto side=[](J p)->fix42::Side{return {J{{"party",J::array({p})}}.dump(),{1301035,1301036,1301037,1301038,1301040}};};
    std::array<fix42::Side,2> teams{side(me),side(foe)};
    if(s)std::swap(teams[0],teams[1]);
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,teams,seed);
    J frames=J::array();
    auto frame=[&](){
        auto v=J::parse(ctl.inspect(id)->state_json);
        J out=J::array();
        for(int i:{s,1-s}){
            const auto& f=v[i?"player1":"player0"];
            const auto& p=f.at("pet");
            J pp=J::object(),st=J::object();
            for(auto& m:p.at("skills"))pp[m.at("id").dump()]=m.at("pp");
            for(auto& a:f.at("abnormalStates"))st[a.at("id").dump()]=a.at("remaining");
            out.push_back(J{{"hp",p.at("hp")},{"pp",pp},{"st",st}});
        }
        frames.push_back(out);
    };
    frame();
    auto act=[&](int a,int b){fix42::submit(ctl,id,s?std::array<int,2>{b,a}:std::array<int,2>{a,b});frame();};
    act(c.move,0);
    if(reply)act(0,reply);
    return frames;
}
}
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    int failures=0;
    for(const auto& c:cases)if(c.move)for(int s:{0,1}){
        bool ok=true;
        int witnesses=0;
        J sample;
        if(c.move==38553){
            for(unsigned seed=1;seed<=512;++seed){
                auto v=battle(c,s,seed,0);
                if(seed==1)sample=v;
                if(v[1][1]["hp"]==359){++witnesses;sample=v;}
            }
            ok=witnesses>0;
        }else if(c.move==38472){
            for(unsigned seed=1;seed<=8;++seed){
                auto v=battle(c,s,seed,0);
                sample=v;
                ok&=v[1][0]["hp"]==0&&v[1][1]["hp"]==v[0][1]["hp"]&&(v[1][1]["st"].contains("0")||v[1][1]["st"].contains("21"));
            }
        }else{
            for(unsigned seed=1;seed<=4;++seed){
                auto v=battle(c,s,seed,24780),control=battle(c,s,seed,24780,true);
                auto mid=std::to_string(c.move);
                ok&=v==control&&v[1][0]["pp"].at(mid)<v[0][0]["pp"].at(mid)
                    &&v[2][1]["pp"].at("24780")<v[1][1]["pp"].at("24780");
                if(seed==1)sample=J::array({v,control});
            }
            if(c.move==26922){
                for(unsigned seed=1;seed<=16;++seed){
                    auto v=battle(c,s,seed,19368),control=battle(c,s,seed,19368,true);
                    if(v[2][1]["st"].contains("23")&&!control[2][1]["st"].contains("23"))++witnesses;
                }
                ok&=witnesses>0;
            }
        }
        failures+=!ok;
        std::cout<<(ok?"OK":"FAIL")<<" move="<<c.move<<" side="<<s<<" witnesses="<<witnesses<<" sample="<<sample<<std::endl;
    }
    std::cout<<"failed="<<failures<<std::endl;
    return failures?1:0;
}
