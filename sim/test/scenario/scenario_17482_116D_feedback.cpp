// 词条08:102-106。吹飞后用813、1289、1192；敌方实际下降后自身复零。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(auto [p,m]:std::vector<std::pair<int,int>>{{3237,30131},{3954,26949},{4600,37093}}){
        Match d(s,p,12);
        d.turn(pass,20016);
        int before=d.lv(0),other=d.lv(1);
        d.turn(m);
        check(before==-1&&other==0&&d.lv(0)==0&&d.lv(1)==(m==37093?-1:-2),s,
              "吹飞→反馈，己前/己后/敌前/敌后",m,before,d.lv(0),other,d.lv(1));
    }
    Match d(s,3237,12,68,0,0,0,3577);
    d.turn(pass,20016);
    int before=d.lv(0);
    d.turn(30131,swapIn);
    check(before==-1&&d.lv(0)==before&&d.lv(1)==0,s,"换入免弱光螳螂，反馈不应重置",before,d.lv(0),d.lv(1));
});}
