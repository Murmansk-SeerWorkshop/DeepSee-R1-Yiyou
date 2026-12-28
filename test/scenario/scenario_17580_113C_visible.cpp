// 通过训练阵容入口提交行动。只取战况上的双方体力、异常及实际扣费。
// 3711-38317-镜-0-19：487 是印记，M4-2 无真回合可断，双方都受伤。
// 4942-38524-镜-0-140：M1-1/M1-2 本击吸血不构成回合效果，反手不能冰封。
// 4946-38538-镜-1-134、万霆雷伊篇 实测、词条444/445：
//   四颗折线当回合末清异常。换一方喝药避免反攻吸血，双方轮换。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
using J=nlohmann::json;
namespace {
fix42::Side team(const char* json){
    auto party=J::array({J::parse(json)});
    return {J{{"party",party}}.dump(),{1301035,1301036,1301037,1301038,1301040}};
}
const auto pet3711=team(R"({"petId":3711,"oracle":true,"trustBar":false,"traitId":2146,"skills":[38318,38317,29299,26358,38319],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
const auto pet4942=team(R"({"petId":4942,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38522,29444,29445,38523,38524],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
const auto pet4946=team(R"({"petId":4946,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38537,29456,29455,38536,38538],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");
const auto pet3056=team(R"({"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}})");

struct View {
    int hp,max,pp;
    J states;
    bool has(int id)const{
        for(auto& s:states)if(s.at("id")==id)return true;
        return false;
    }
};
View read(const J& scene,int side,int move){
    const auto& f=scene.at(side?"player1":"player0");
    const auto& p=f.at("pet");
    for(const auto& m:p.at("skills"))if(m.at("id")==move)
        return {p.at("hp"),p.at("maxHp"),m.at("pp"),f.at("abnormalStates")};
    throw std::runtime_error("缺技能");
}
int failed=0;
void check(const char* name,int role,int hits,int errors){
    bool ok=hits>0 && !errors;
    failed+=!ok;
    std::cout<<(ok?"OK ":"FAIL ")<<name<<" side="<<role<<" observed="<<hits<<" errors="<<errors<<std::endl;
}
J battle(fix42::Side one,fix42::Side two,int a,int b,int seed){
    LocalBattleControl ctl;
    auto id=fix42::open(ctl,{one,two},seed);
    fix42::submit(ctl,id,{a,b});
    return J::parse(ctl.inspect(id)->state_json);
}
}
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int side:{0,1}){
        int n=0,err=0;
        for(int seed=1;seed<=16;++seed){
            auto s=battle(pet3711,pet3711,38317,38317,seed);
            auto a=read(s,side,38317), b=read(s,1-side,38317);
            if(a.pp!=19 || b.pp!=19 || a.hp>=a.max){
                if(!err++)std::cout<<"38317 seed="<<seed<<" hp="<<a.hp<<"/"<<a.max<<" pp="<<a.pp<<","<<b.pp<<std::endl;
            }
            ++n;
        }
        check("2492 宁界之律不算回合",side,n,err);
        n=err=0;
        for(int seed=1;seed<=16;++seed){
            auto s=battle(pet4942,pet4942,38524,38524,seed);
            auto a=read(s,side,38524), b=read(s,1-side,38524);
            if(a.pp!=4 || b.pp!=4 || a.has(15) || a.has(21)){
                if(!err++)std::cout<<"38524 seed="<<seed<<" hp="<<a.hp<<" states="<<a.states<<" pp="<<a.pp<<","<<b.pp<<std::endl;
            }
            if(a.hp<a.max)++n;
        }
        check("1249 本击回复不算回合",side,n,err);
        n=err=0;
        // 19366 自带两回合增伤，是能真断的正对照（同后-0-140）。
        for(int seed=1;seed<=16;++seed){
            auto s=side?battle(pet3056,pet4942,19366,38524,seed):battle(pet4942,pet3056,38524,19366,seed);
            auto a=read(s,1-side,19366);
            if(a.has(15) && a.pp==19 && a.hp<a.max)++n;
        }
        check("1959 真回合仍触发冰封",side,n,err);
        n=err=0;
        for(int seed=1;seed<=256;++seed){
            auto s=battle(pet4946,pet4946,side?38538:0,side?0:38538,seed);
            auto a=read(s,side,38538);
            // 满血喝药后被雷·神天明闪命中，抵抗麻痹后吃70%吸取，低血救回。
            // 同时统计未触发救回的麻痹局，避免只靠空场或未命中通过。
            if(a.hp==a.max && a.has(21)){
                if(!err++)std::cout<<"38538 seed="<<seed<<" hp="<<a.hp<<" states="<<a.states<<std::endl;
            }
            if(a.hp==a.max && !a.has(0))++n;
        }
        check("2548 救回当轮清抵抗",side,n,err);
    }
    return failed?1:0;
}
