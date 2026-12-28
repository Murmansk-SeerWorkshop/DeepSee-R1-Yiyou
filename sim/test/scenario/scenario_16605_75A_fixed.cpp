// 规则依据：实测按减免量取整。竞技固定伤害同术语七、圣甲·盖亚 M2-1。
// M159+。沿用原局培养。0 表示跳过，不改状态或随机源。
#include "fix42_lab.h"
const std::array<fix42::Side,2> teams{{
    {R"({"party":[{"petId":4808,"skills":[38054,29128,29127,38053,38055],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[6,50],[7,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}},{"petId":3788,"skills":[32911,26543,26542,32907,32912],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[0,50],[7,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}},{"petId":4840,"skills":[38162,29198,29197,38161,38163],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[8,50],[23,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}},{"petId":3056,"skills":[19368,24780,24779,19366,19369],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644],"titleId":471,"resist":{"control":[[6,50],[22,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}},{"petId":4717,"skills":[28942,37751,28941,37749,37752],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,6,0,252],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644],"titleId":471,"resist":{"control":[[7,50],[15,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}},{"petId":4554,"skills":[36856,28442,28441,36851,36857],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[9,50],[6,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}},
    {R"({"party":[{"petId":3414,"skills":[30994,25605,25604,30992,30995],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,6,0,252],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644],"titleId":471,"resist":{"control":[[23,50],[22,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035,1301036,1301037,1301038,1301040}}
}};
int main(){
    if(!PetFactory::initialize_runtime_data()) return 2;
    int cases=0, failures=0;
    for(unsigned seed=1;seed<=96;++seed){
        LocalBattleControl ctl;
        auto id=fix42::open(ctl,teams,seed);
        auto& c=*ctl.context(id);
        auto hp=[&](int s){return fix42::on_field(c,s).hp;};
        [[maybe_unused]] int a=hp(0),b=hp(1);
        int redHit[2]={-1,-1};
        const_cast<BattleContext&>(c).event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED,0,c.roundCount,0,false,
            [&](BattleContext* battle,const BattleEvent& e){
                redHit[e.actor]=battle->resolvedDamage.final;
            },WatcherScope::TEAM,0);
        auto turn=[&](int left,int right){
            for(int j=0;j<2;++j){
                int s=c.current_player_id_,move=s?right:left,slot=-1;
                for(int n=0;n<5;++n) if(fix42::on_field(c,s).skills[n].id==move) slot=n;
                auto r=ctl.submit(id,s,move?BattleCloneAction::SelectSkill:BattleCloneAction::Skip,move?slot:-1);
                if(!r.primary) throw std::runtime_error(r.primary.error);
            }
        };
        auto check=[&](const char* rule,int actual,int expected){
            if(!cases || (actual!=expected && !failures))
                std::cout<<(actual==expected?"OK ":"FAIL ")<<rule<<" seed="<<seed<<" got="<<actual<<" want="<<expected<<std::endl;
            ++cases;
            failures+=actual!=expected;
        };
        // 索伦森无提升免红。魂印吸取一半、晨曦和1522都穿过免红。
        turn(38055,0);
        if(redHit[0]!=0) continue;
        check("1522",hp(1),b-(b/2-(b/2)*25/100)-150-(150-150*25/100));
    }
    std::cout<<"cases="<<cases<<" failures="<<failures<<std::endl;
    return cases<3 || failures;
}
