// 术语10:13-25，08:174。霍光第五2016天然随机一种控制。逐一在被控时点高速移动，读下一轮面板。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    std::set<int> need{0,7,8,9,15,19,22,23,27,39,40,41};
    for(int seed=1;seed<=512&&!need.empty();++seed){
        Match d(s,4515,12,seed,0,0,12);
        d.turn(36657);
        auto st=d.view(1).at("abnormalStates");
        if(st.size()!=1)continue;
        int code=st.at(0).at("id"),left=d.status(1,code);
        if(!need.erase(code))continue;
        bool blocked=true;
        for(int t=0;t<left;++t){
            d.turn(pass,20017);
            blocked&=d.lv(1)==(code==15&&t+1==left?-1:0);
        }
        check(blocked&&!d.status(1,code),s,"霍光第五→被控高速移动，种子/异常/剩余/等级",seed,code,left,d.card(1).at("levels"));
        int next=0;
        switch(code){
        case 15: next=5;break;
        case 22: next=2;break;
        case 23: for(int x:{24,25,26})if(d.status(1,x))next=x;break;
        case 27: next=1;break;
        case 39: next=29;break;
        case 40: next=30;break;
        default: continue;
        }
        bool ok=next&&d.status(1,next)>=2&&d.status(1,next)<=(code==40?2:3);
        if(code==15)ok&=d.lv(1)==-1;
        if(code==22)ok&=d.lv(1,5)==-1;
        if(code==27)ok&=d.lv(1,0)==-1&&d.lv(1,1)==-1;
        check(ok,s,"自然衍化，原编号/新状态/等级",code,d.view(1).at("abnormalStates"),d.card(1).at("levels"));
    }
    check(need.empty(),s,"尚未覆盖的控制数",need.size());
    for(int code:{8,41}){
        bool seen=false;
        for(int seed=1;seed<=512&&!seen;++seed){
            Match d(s,4515,12,seed,0,0,12);
            d.turn(36657);
            if(!d.status(1,code)||d.view(1).at("abnormalStates").size()!=1)continue;
            if(code==8&&d.status(1,8)<2)continue;
            seen=true;
            if(code==41){
                d.turn(swapIn,20017);
                check(d.lv(1)==2,s,"狂信来源离场后可行动",seed,d.lv(1));
            }else{
                d.turn(swapIn);
                if(!d.status(1,8))throw std::runtime_error("受到攻击前睡眠已清");
                int h=d.hp(1);
                d.turn(10008);
                check(d.hp(1)<h&&!d.status(1,8),s,"睡眠后被攻击唤醒",seed,h,d.hp(1),d.view(1).at("abnormalStates"));
            }
        }
        check(seen,s,"找到独立控制样本",code);
    }
});}
