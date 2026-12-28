// 实测：未消除不补，消除后异常未生效才补。
// 预期，使用官方技能，双方通过 FSM 提交。
#include "add03_match.h"
using namespace add03;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    // 剧毒粉 28858，100%中毒。延时至最后一轮和过期后一轮，避免刷新原来的窗口。
    for(auto [pet,move]:std::vector<std::pair<int,int>>{{4444,29345},{4354,27923},{3983,27025},
                                                        {4163,27438},{4126,27347}}){
        for(int delay:{3,4}){
            Match m(host(pet,0,move),host(3983,0,28858,100,60000));
            m.play(0,kPass);
            for(int i=1;i<delay;i++)m.play(kPass,kPass);
            m.play(kPass,0);
            check(move,"四轮免控",delay==4,m.status(0,1));
            check(move,"反弹中毒",delay==3,m.status(1,1));
        }
    }
    {
        Match m(host(4354,2500,27922),host(3983,0,28858,100));
        m.play(kPass,2);m.play(kPass,0);
        check(2500,"同类属性免首个异常",0,m.status(0,1));
        m.play(kPass,1);m.play(kPass,0);
        check(2500,"改类后不能再次免疫",1,m.status(0,1));
    }
    {
        Match m(host(4126,0,34599),host(3983,0,28858,100));
        m.play(0,0);
        check(1399,"无可断时不免",1,m.status(0,1));
        m.play(kPass,0);
        check(1399,"第二次中毒",1,m.status(0,1));
    }
    {
        Match m(host(4163,0,34778,500,12000,2000),host(3983,0,28858,100));
        m.play(0,0);
        check(1258,"高伤免异常",0,m.status(0,1));
        m.play(kPass,0);
        check(1258,"用完后中毒",1,m.status(0,1));
    }
    {
        Match m(host(3983,0,27025),host(3983,0,28858,100));
        m.play(0,1);
        for(int i=0;i<3;i++){
            m.play(kPass,2);
            check(1165,"攻击后两轮属性白板",i<2?0:2,m.level(1));
        }
    }
    for(int delay:{0,1,2,3}){
        auto q=plain();set_crit_sixteenths(q,16);
        Match m(host(4354,0,27922),q);
        if(delay)m.play(0,kPass);
        for(int i=1;i<delay;i++)m.play(kPass,kPass);
        m.play(delay?kPass:0,0);
        check(692,"三轮暴击免伤",delay==3,m.hp(0)<12000);
        check(692,"暴击反伤",delay<3,m.hp(1)<60000);
    }
    for(int delay:{0,1,2,3}){
        auto q=host(4444,0,10004,100);
        Match m(host(4354,0,27923),q);
        if(delay)m.play(0,kPass);
        for(int i=1;i<delay;i++)m.play(kPass,kPass);
        m.play(delay?kPass:0,0);
        check(1235,"三轮闪避",delay==3,m.hp(0)<12000);
    }
    {
        auto q=host(4444,0,38383,100);
        Match m(host(4354,0,27923),q);
        m.play(0,0);
        int n=0;
        for(int i=0;i<5;++i)n+=pp(m,1,i)==0;
        check(1235,"必中未闪避清两招",2,n);
    }
    return finish();
}
