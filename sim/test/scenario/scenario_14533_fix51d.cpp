// 规则依据：实测按减免量取整。竞技固定伤害同术语七、圣甲·盖亚 M2-1。
// 星魂篇 实测。当轮后手也立即吸取，免百分比则补真伤。
// W31582-、W28933- 双方装备及体力取自参考实战。
#include "fix42_lab.h"
namespace {
using namespace fix42;
const std::array<fix42::Side, 2> immune{{
    {R"({"party":[{"petId":4677,"skills":[37515,37514,37513,37512,28810],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[8,50],[15,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301099, 1301100, 1301101, 1301102, 1301040}},
    {R"({"party":[{"petId":3550,"skills":[31581,25899,25898,31577,31582],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42742,42694,42691],"titleId":471,"resist":{"control":[[9,50],[6,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}}
}};

const std::array<fix42::Side, 2> ordinary{{
    {R"({"party":[{"petId":4677,"skills":[37515,37514,37513,37512,28810],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[8,50],[15,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301099, 1301100, 1301101, 1301102, 1301040}},
    {R"({"party":[{"petId":4712,"skills":[28936,28935,28934,28933,28937],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42693,42692,42695],"titleId":471,"resist":{"control":[[9,50],[6,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}}
}};

bool fight(const std::array<Side,2>& team,int attack,int left,int right){
    const std::array<SeerRobot,2> robots{robot(team[0]),robot(team[1])};
    for(unsigned seed=1;seed<=2048;++seed){
        LocalBattleControl ctrl;
        auto m=ctrl.start(robots,seed,50,true,true,BattleFsm::LogMode::Quiet);
        if(!m) throw std::runtime_error(m.error);
        submit(ctrl,m.id,{37513,attack});
        const auto& board=*ctrl.context(m.id);
        if(on_field(board,0).hp==left && on_field(board,1).hp==right){
            std::cout<<"OK 37513 vs "<<attack<<" "<<left<<"/"<<right<<" seed="<<seed<<std::endl;
            return true;
        }
    }
    std::cout<<"FAIL 37513 vs "<<attack<<" expected "<<left<<"/"<<right<<" matched=0/2048"<<std::endl;
    return false;
}
}
int main(){
    if(!PetFactory::initialize_runtime_data()) return 2;
    const bool a=fight(immune,31582,522,733);
    const bool b=fight(ordinary,28933,1042,790);
    return a && b ? 0:1;
}
