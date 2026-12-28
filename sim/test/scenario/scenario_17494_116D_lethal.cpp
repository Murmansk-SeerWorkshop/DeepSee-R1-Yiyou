// 无极圣武篇24、171。神印叠三层后反复进场，剩余体力已经不够承受神印真伤时，砥砺不能从零救回。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,3056,12,68,0,0,3986,4800);
    bool reached=false;
    for(int i=0;i<19;++i){
        d.turn(pass,swapIn);
        if(d.hp(1)==0)break;
        int before=d.view(1).at("party").at(0).at("hp");
        d.turn(pass,swapBack);
        // 启灵元神篇54，第3层为元神上限1/4。只在能直接判定致死时核对。
        if(i>=2&&4*before<=d.shown(0).at("party").at(1).at("maxHp").get<int>()){
            check(d.hp(1)==0,s,"满三层神印致死，砥砺不回",i+1,before,d.hp(1));
            reached=true;break;
        }
        if(!d.hp(1))break;
    }
    check(reached,s,"进入神印致死分支");
});}
