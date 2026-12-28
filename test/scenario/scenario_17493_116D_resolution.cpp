// 无极圣武篇24、171，启灵元神篇54，10:67，官方300。只在换入时吃神印。
// 砥砺持有者本轮没有执行异常。敌方希拓烧伤禁疗和米蒂欧主动附加异常都不应阻止体力调整。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(int enemy:{12,4622,4945}){
        Match control(s,3056,enemy,68,0,0,12,3986);
        Match covered(s,4800,enemy,68,0,0,12,3986);
        for(auto* m:{&control,&covered})m->turn(swapIn,enemy==4945?29453:pass);
        int hit=control.card(0).at("maxHp").get<int>()-control.hp(0);
        int net=covered.card(0).at("maxHp").get<int>()-covered.hp(0);
        check(hit>0&&net>0&&5*net>=hit&&5*net<hit+5,s,"换入波克尔神印，敌方/无砥砺/有砥砺/异常",enemy,hit,net,covered.view(0).at("abnormalStates"));
    }
});}
