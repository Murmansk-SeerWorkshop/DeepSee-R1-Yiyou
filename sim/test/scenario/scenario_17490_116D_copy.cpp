// 参考《术语一览》章节与行号 08:10、49、57、64、73-74、79、151、164。用霸威冠宇和晨曦支撑连续承受两次第五，
// 等三轮受攻强化结束再复制，其他判据取官方20016、20017、1012、849、2329。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match e(s,4329,3056,68,0,447);
    e.turn(pass,24780);
    for(int i=0;i<3;++i)e.turn(pass);
    for(int goal:{1,2}){
        e.turn(36696,300656);
        bool good=true;
        for(int i=0;i<6;++i)good&=e.lv(0,i)==goal&&e.lv(1,i)==1;
        check(good,s,"至暗连续复制六项",goal,e.card(0).at("levels"),e.card(1).at("levels"),e.hp(1));
    }
    Match a(s,12,12,68,0,0,3056);
    a.turn(20017);
    check(a.card(0).at("levels")==J::array({0,0,0,0,2,0}),s,"高速移动六格",a.card(0).at("levels"));
    a.turn(swapIn);a.turn(swapBack);
    check(a.card(0).at("id")==12&&a.lv(0)==0,s,"换盖亚再换回清强化",a.lv(0));
    a.turn(pass,20016);a.turn(swapIn);a.turn(swapBack);
    check(a.card(0).at("id")==12&&a.lv(0)==0,s,"吹飞后换回清弱化",a.lv(0));
    Match b(s,4500,12);
    b.turn(pass,20017);
    int old=b.lv(1);b.turn(36633);
    check(old==2&&b.lv(1)==0,s,"瓏灵·缃清强",old,b.lv(1));
    Match c(s,4329,12);
    c.turn(pass,20017);c.turn(35660);
    check(c.lv(1)==-2,s,"静夜沉沉反强",c.lv(1));
    Match f(s,3524,12);
    f.turn(pass,20017);f.turn(29142);
    check(f.lv(0)==2&&f.lv(1)==2,s,"王·御古夷庚正槽赋值",f.lv(0),f.lv(1));
    Match g(s,3425,12);
    g.turn(25635);
    int k=0;
    for(int i=0;i<6;++i)k+=g.lv(0,i)==1&&g.lv(1,i)==-1;
    check(k==3,s,"御灵圣光吸三项",g.card(0).at("levels"),g.card(1).at("levels"));
    Match h(s,4647,12);
    h.turn(pass,20017);h.turn(37375);
    check(h.lv(0)==2&&h.lv(1)==0&&h.full(0).at("shield")==300,s,"星光·究极吸取成功授盾",h.lv(0),h.lv(1),h.full(0).at("shield"));
});}
