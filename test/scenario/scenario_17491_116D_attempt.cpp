// 参考《术语一览》章节与行号 10:35-38、44-48。逐种弱化独立开局，凝滞应当直接拒绝切换，重新提交空过。
// 先对照无凝滞可以换。异常扣血只用原件的八分之一比例和玩家面板。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match free(s,4956,12,68,0,0,12,3056);
    free.turn(swapIn,swapIn);
    check(free.card(1).at("id")==3056,s,"无凝滞可换盖亚");
    std::set<int> need{1,2,4,5,28,30,31,32};
    for(int seed=1;seed<=768&&!need.empty();++seed){
        Match d(s,4956,12,seed,0,0,12,3056);
        d.turn(38599);
        auto st=d.view(1).at("abnormalStates");
        if(st.size()!=1)continue;
        int code=st.at(0).at("id"),left=d.status(1,code);
        if(left<2||!need.erase(code))continue;
        int before=d.hp(1),cap=d.card(1).at("maxHp");
        if(code==32){
            bool rejected=false;
            for(int i=0;i<2;++i){
                int who=d.ctl.inspect(d.id)->next_player;
                if(who!=s)rejected=!d.ctl.submit(d.id,who,A::ChoosePet,1).primary;
                if((who==s||rejected)&&!d.ctl.submit(d.id,who,A::Skip).primary)
                    throw std::runtime_error("重新提交失败");
            }
            d.refresh();
            check(rejected&&d.card(1).at("id")==12,s,"凝滞禁切，改空过",seed,d.card(1).at("id"));
            continue;
        }
        if(code==31){
            d.turn(swapIn,10008);
            check(d.hp(0)==d.card(0).at("maxHp"),s,"臣服不能造成攻击伤害",seed,d.hp(0));
            continue;
        }
        d.turn(swapIn);
        int mid=d.hp(1);
        d.turn(20017);
        int after=d.hp(1);
        if(code==28)check(mid==before&&after<mid,s,"束缚到期才扣",seed,before,mid,after);
        else if(code==30)check(mid<before&&after<mid,s,"沉默每轮皆扣",seed,before,mid,after);
        else check(cap-8*(mid-after)>=0&&cap-8*(mid-after)<8,s,"对手行动开始扣上限八分之一，异常/种子/上限/前/后",code,seed,cap,mid,after);
    }
    check(need.empty(),s,"尚未覆盖的弱化数",need.size());
});}
