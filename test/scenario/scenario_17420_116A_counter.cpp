// 《时点一览》249–262，芳馨·茉蕊儿(觉) M2-3、星光·鲁斯王 M3-1。
// 锁伤与无法造成伤害先于克制。普通攻击与反击都要让对方有机会真正出手。
#include "duel_116A.h"
using namespace timing116;
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    for (int s:{0,1}) {
        Game flower(s,side({p3613}),side({p4648}));
        flower.turn(0,2);
        check(flower.pp(0,0)==4 && flower.pp(1,2)==4 &&
              flower.hp(1)>0 && flower.hp(1)<flower.full(1) && flower.hp()<flower.full(),
              s,"王·苍生烂漫先手吸取封攻伤，后手克制应反伤",
              {flower.hp(),flower.hp(1),flower.pp(0,0),flower.pp(1,2)});
        Game bow(s,side({p12,p4648}),side({p4661}));
        bow.turn(swapTo(1),0);
        int submitted=bow.status(0,31), before=bow.hp();
        bow.turn(2,3);
        check(submitted>0 && bow.pp(0,2)<5 && bow.hp()<before && bow.hp(1)<bow.full(1),
              s,"千秋虔抓中切挂臣服，孑身诫打中，后手克制仍可反伤",
              {submitted,before,bow.hp(),bow.hp(1),bow.pp(0,2)});
        // 沧岚篇155–166。澥宇浮岚消盾双泪，洛渚凌波两次。药剂补到高于对手，
        // 让苍生烂漫触发836抢先；对手仍存活且命中，四泪也不能穿1867。
        Game water(s,side({p3613_1},true),side({p3740_0_260}),6);
        water.turn(potion,0);
        water.turn(potion,1);
        water.turn(potion,1);
        for(int i=0;i<3;++i) water.turn(potion);
        auto display=Json::parse(water.view().state_json).at("storage").at("pets");
        bool four=false;
        for(auto& m:display)
            if(m.at("name").get<std::string>().find("蚀砚之泪滴数")!=std::string::npos &&
               m.at("value")=="4") four=true;
        int start=water.hp();
        water.turn(0,0);
        check(four && start>water.full(1) && water.hp(1)>0 && water.hp(1)<water.full(1)
              && water.hp()==start && water.pp(0,0)==4,s,"四泪不能穿先手1867",
              {four,start,water.hp(),water.hp(1),water.pp(0,0)});
    }
    return failed?1:0;
}
