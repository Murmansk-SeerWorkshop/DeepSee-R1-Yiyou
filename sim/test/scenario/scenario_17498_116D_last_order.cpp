// 每次按前台PP检查，冰封可能使一次提交未形成出招。补充活力药后再申请封属。
// 先证明第四次强制锁招，再看失明下同一招能否连用。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(bool blind:{false,true}){
        int valid=0,denied=0,bad=0;
        for(int seed=1;seed<=48;++seed){
            Match d(s,3940,4604,seed,462,0,3577);
            auto pp=[&](int n){return d.card(n).at("skills").at(n?2:1).at("pp").get<int>();};
            for(int k=0;k<7&&pp(1)>2;++k)d.turn(pp(0)>0?29135:300018,28598);
            if(pp(1)!=2||d.ended())throw std::runtime_error("未完成三次属性招");
            if(blind){
                d.turn(swapIn);d.turn(26031);
                if(!d.status(1,20))continue;
            }
            ++valid;
            d.turn(blind?pass:(pp(0)>0?29135:300018),28598);
            bad+=pp(1)!=1;
            try{d.turn(pass,28598);}catch(const std::exception& e){
                if(std::string(e.what()).find("action rejected")==std::string::npos)throw;
                ++denied;continue;
            }
            bad+=pp(1)!=0;
        }
        check(valid>20&&denied==(blind?0:valid)&&bad==0,s,"实扣三次后，失明/样本/锁定/扣费异常",blind,valid,denied,bad);
    }
});}
