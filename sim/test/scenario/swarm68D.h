#pragma once
// 阵容来自 常用阵容。走正式 JSON 组队和行动入口，
// 断言只看 inspect 的客户端快照。正数为招式号，0 空过，负数为第几只（从 1 起）。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
namespace d68 {
using J=nlohmann::json;
using Act=BattleCloneAction;
inline J pet(int id) {
    switch(id) {
        case 3237: return J::parse(R"({"petId":3237,"skills":[30133,25172,25171,30131,30134],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644]}})");
        case 3430: return J::parse(R"({"petId":3430,"skills":[29448,31084,25650,31080,31085],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,6,0,0,252],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40517,40635,40516]}})");
        case 3524: return J::parse(R"({"petId":3524,"skills":[38075,38074,29142,25893,38076],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644]}})");
        case 3623: return J::parse(R"({"petId":3623,"skills":[37463,37462,37461,26159,37464],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,6,0,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644]}})");
        case 3724: return J::parse(R"({"petId":3724,"skills":[36744,28381,28380,32587,36745],"oracle":true,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644]}})");
        case 3954: return J::parse(R"({"petId":3954,"skills":[36669,28341,26950,26949,36670],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4187: return J::parse(R"({"petId":4187,"skills":[29399,34905,27499,34901,34906],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4386: return J::parse(R"({"petId":4386,"skills":[35944,27997,27996,35940,35945],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4500: return J::parse(R"({"petId":4500,"skills":[28327,36634,36633,36632,28328],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4554: return J::parse(R"({"petId":4554,"skills":[36856,28442,28441,36851,36857],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4732: return J::parse(R"({"petId":4732,"skills":[37813,28977,28976,37812,37815],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4912: return J::parse(R"({"petId":4912,"skills":[38425,29373,29372,38424,38426],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4950: return J::parse(R"({"petId":4950,"skills":[38567,29467,29466,38566,38568],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4358: return J::parse(R"({"petId":4358,"skills":[35813,27934,27933,35809,38358],"oracle":true,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4840: return J::parse(R"({"petId":4840,"skills":[38162,29198,29197,38161,38163],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4875: return J::parse(R"({"petId":4875,"skills":[38283,29276,29275,38282,38284],"oracle":false,"trustBar":false,"traitId":2144,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        case 4126: return J::parse(R"({"petId":4126,"skills":[34598,27348,27347,34594,34599],"oracle":false,"trustBar":false,"traitId":2146,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716]}})");
        default: throw std::runtime_error("unknown party member");
    }
}
inline fix42::Side party(std::initializer_list<int> ids) {
    J list=J::array();
    for(int id:ids) list.push_back(pet(id));
    return {J{{"party",list}}.dump(),{}};
}
struct Duel {
    LocalBattleControl ctl;
    LocalBattleControl::Id id;
    J state;
    Duel(std::initializer_list<int> a,std::initializer_list<int> b,unsigned seed=1) {
        id=fix42::open(ctl,{party(a),party(b)},seed);
        read();
    }
    Duel(const std::array<fix42::Side,2>& teams,unsigned seed) {
        id=fix42::open(ctl,teams,seed);
        read();
    }
    void read() { state=J::parse(ctl.inspect(id).value().state_json); }
    const J& player(int s) const { return state.at(s?"player1":"player0"); }
    const J& front(int s) const { return player(s).at("pet"); }
    int hp(int s) const { return front(s).at("hp"); }
    int cap(int s) const { return front(s).at("maxHp"); }
    int mark(int s,const std::string& name) const {
        for(const auto& m:player(s).at("marks")) if(m.at("name")==name) return m.at("count");
        return 0;
    }
    void submit(int s,int action) {
        Act op=Act::Skip;
        int k=0;
        if(action<0) { op=Act::ChoosePet; k=-action-1; }
        if(action>0) {
            op=Act::SelectSkill;
            const auto& bar=front(s).at("skills");
            while(k<5 && bar.at(k).at("id")!=action) ++k;
            if(k==5) throw std::runtime_error("move absent");
        }
        auto r=ctl.submit(id,s,op,k);
        if(!r.primary) throw std::runtime_error(r.primary.error);
        read();
    }
    void play(int a,int b) {
        for(int n=0;n<2;++n) {
            int s=state.at("inputPlayer");
            submit(s,s?b:a);
        }
        std::cout<<a<<"/"<<b<<" hp "<<hp(0)<<"/"<<hp(1)<<std::endl;
    }
};
inline void check(bool ok,const char* note) {
    std::cout<<(ok?"OK ":"FAIL ")<<note<<std::endl;
    if(!ok) throw std::runtime_error(note);
}
} // namespace d68

// 已有实测口径见 scenario_037、961。换下再登与本场第一次使用等效。
// 样本取相同种子集合，比较存活上端点，避开暴击与红伤浮动。
namespace d68 {
inline int return_damage(int user,int move) {
    if(!PetFactory::initialize_runtime_data()) return 2;
    auto best=[&](bool prior) {
        int best_hp=-1;
        for(int seed=1;seed<=128;++seed) {
            Duel d({user,3237},{4386,4187},seed);
            d.play(prior?move:0,0);
            if(d.hp(1)==0) { d.submit(1,-2); d.play(-2,0); }
            else d.play(-2,-2);
            d.play(-1,0);
            d.play(move,0);
            if(d.hp(1)<d.cap(1)) best_hp=std::max(best_hp,d.hp(1));
        }
        return best_hp;
    };
    int first=best(false),again=best(true);
    std::cout<<"首次与重登 "<<first<<"/"<<again<<std::endl;
    check(first>0 && first==again,"下场重置递增档");
    return 0;
}
} // namespace d68
