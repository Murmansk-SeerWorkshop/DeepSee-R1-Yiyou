// 官方effect_des 18、词条10:43。光之惩戒施加失明后换波克尔，隔开疲惫反控。
// 100命中非必中、必中攻击都应出现两种结果。256次按50%做双侧宽区间，属性招不受影响。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(int move:{10008,19369,20016,20017}){
        int n=0,success=0;
        for(int seed=1;seed<=512&&n<256;++seed){
            Match d(s,3577,move==19369?3056:12,seed,0,0,12);
            d.turn(26031);
            if(!d.status(1,20))continue;
            ++n;
            d.turn(swapIn,move);
            if(d.card(0).at("id")!=12)throw std::runtime_error("未换入");
            success+=move==20016?d.lv(0)==-1:move==20017?d.lv(1)==2:d.hp(0)<d.card(0).at("maxHp").get<int>();
        }
        check(n==256&&((move==20016||move==20017)?success==n:success>=88&&success<=168),
              s,"失明后换入波克尔，招号/有效/总数",move,success,n);
    }
});}
