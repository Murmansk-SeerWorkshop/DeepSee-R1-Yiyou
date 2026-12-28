// 常用阵容 的实配，培养取310档和神话称号。只用正式建队、提交和玩家快照。
#pragma once
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
#include <set>
namespace check116d {
using J=nlohmann::json;
using A=BattleCloneAction;
inline J pet(int id) {
    switch(id) {
    case 12: return J::parse(R"({"petId":12,"skills":[10008,20016,20017,10039,10036],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4532: return J::parse(R"({"petId":4532,"skills":[36746,28382,28383,36748,28384],"oracle":false,"traitId":2146,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":16,"ev":[0,255,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3577: return J::parse(R"({"petId":3577,"skills":[31846,26032,26031,31844,31847],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3056: return J::parse(R"({"petId":3056,"skills":[19368,24780,24779,19366,19369],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3237: return J::parse(R"({"petId":3237,"skills":[30133,25172,25171,30131,30134],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3954: return J::parse(R"({"petId":3954,"skills":[36669,28341,26949,33751,36670],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4600: return J::parse(R"({"petId":4600,"skills":[37093,28587,28586,37090,37094],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4515: return J::parse(R"({"petId":4515,"skills":[36656,36655,28335,28334,36657],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3033: return J::parse(R"({"petId":3033,"skills":[19281,24736,24737,19285,19286],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4329: return J::parse(R"({"petId":4329,"skills":[35664,27863,27862,35660,36696],"oracle":true,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3524: return J::parse(R"({"petId":3524,"skills":[38075,38074,29142,25893,38076],"oracle":true,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4500: return J::parse(R"({"petId":4500,"skills":[28327,36634,36633,36635,28328],"oracle":false,"traitId":2146,"trustBar":false,"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4647: return J::parse(R"({"petId":4647,"skills":[37375,28734,28735,37379,37380],"oracle":false,"traitId":2146,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,255,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4956: return J::parse(R"({"petId":4956,"skills":[38599,38598,38597,38592,29485],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3425: return J::parse(R"({"petId":3425,"skills":[38525,31056,25636,25635,37198],"oracle":true,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3940: return J::parse(R"({"petId":3940,"skills":[33691,29135,26920,33693,33694],"oracle":true,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4945: return J::parse(R"({"petId":4945,"skills":[38533,29453,29454,38534,38535],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4649: return J::parse(R"({"petId":4649,"skills":[37388,28740,28741,37392,37382],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3550: return J::parse(R"({"petId":3550,"skills":[31581,25899,25898,31577,31582],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4599: return J::parse(R"({"petId":4599,"skills":[37083,28583,28584,37087,37088],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,0,128,128,0,254],"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4800: return J::parse(R"({"petId":4800,"skills":[38087,29150,29149,38086,38088],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[254,0,0,0,4,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3986: return J::parse(R"({"petId":3986,"skills":[33893,27021,27020,33889,33894],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4622: return J::parse(R"({"petId":4622,"skills":[37221,28660,28659,37218,37222],"oracle":false,"traitId":1349,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4604: return J::parse(R"({"petId":4604,"skills":[37113,28599,28598,37110,37114],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3886: return J::parse(R"({"petId":3886,"skills":[37810,37809,28973,26781,37811],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[255,0,0,0,255,0],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 3983: return J::parse(R"({"petId":3983,"skills":[29193,33902,27025,33898,37964],"oracle":true,"traitId":1349,"trustBar":false,"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    case 4921: return J::parse(R"({"petId":4921,"skills":[38451,29391,29390,38450,38452],"oracle":false,"traitId":2144,"trustBar":false,"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471,"resist":{"damage":[35,35,35]}}})");
    default: throw std::runtime_error("无此阵容");
    }
}
inline std::vector<int> suit(int id) {
    if(id==447)return {1301035,1301036,1301037,1301038};
    if(id==462)return {1301099,1301100,1301101,1301102};
    if(id)throw std::runtime_error("套装编号有误");
    return {};
}
constexpr int pass=0, swapIn=-1, swapBack=-2;
struct Match {
    LocalBattleControl ctl;
    LocalBattleControl::Id id;
    int side;
    J panel;
    Match(int s,int p,int q,unsigned seed=68,int sa=0,int sb=0,int pa=0,int pb=0):side(s){
        std::array<fix42::Side,2> teams;
        for(int n:{0,1}){
            J j; j["party"]=J::array({pet(n?q:p)});
            if(int back=n?pb:pa)j["party"].push_back(pet(back));
            teams[s^n]={j.dump(),suit(n?sb:sa)};
        }
        id=fix42::open(ctl,teams,seed);
        refresh();
    }
    void refresh(){panel=J::parse(ctl.inspect(id).value().state_json);}
    const J& view(int n)const{return panel.at((side^n)?"player1":"player0");}
    const J& card(int n)const{return view(n).at("pet");}
    int hp(int n)const{return card(n).at("hp");}
    int lv(int n,int k=4)const{return card(n).at("levels").at(k);}
    int status(int n,int k)const{
        for(const auto& e:view(n).at("abnormalStates"))if(e.at("id")==k)return e.at("remaining");
        return 0;
    }
    J shown(int n)const{
        // Room::full_state_json 返回的队伍面板。只读所穿装备的属性、护罩与药品清单。
        return J::parse(ctl.context(id)->getFullStateJson()).at((side^n)?"player1":"player0");
    }
    J full(int n)const{auto u=shown(n);return u.at("party").at(u.at("onStage").get<int>());}
    bool ended()const{return ctl.inspect(id)->terminal;}
    void turn(int a,int b=pass){
        for(int i=0;i<2;++i){
            int who=ctl.inspect(id)->next_player;
            if(who<0)throw std::runtime_error("行动前已经结束");
            int n=who^side,m=n?b:a,k=0;
            A op=A::Skip;
            if(m<0){op=A::ChoosePet;k=m==swapIn?1:0;}
            if(m>0){
                op=m>=300000?A::UseMedicine:A::SelectSkill;
                auto options=op==A::UseMedicine?shown(n).at("medicines"):card(n).at("skills");
                while(k<int(options.size())&&options.at(k).at("id")!=m)++k;
                if(k==int(options.size()))throw std::runtime_error("未配备 "+std::to_string(m));
            }
            auto r=ctl.submit(id,who,op,k);
            if(!r.primary)throw std::runtime_error(r.primary.error);
        }
        refresh();
    }
};
inline int failures=0;
template<class... T> void check(bool ok,int side,const char* title,const T&...args){
    std::cout<<(ok?"OK ":"FAIL ")<<"席="<<side<<" "<<title;
    ((std::cout<<" "<<args),...);
    std::cout<<std::endl;
    failures+=!ok;
}
template<class Func> int run(Func f){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int side:{0,1})try{ f(side); }catch(const std::exception& e){check(false,side,"未能完成操作",e.what());}
    return failures?1:0;
}
}
