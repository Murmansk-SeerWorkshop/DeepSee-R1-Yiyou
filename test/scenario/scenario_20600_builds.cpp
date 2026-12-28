// 仅从双方提交后的客户端面板判定，隔离魂印、特性和刻印干扰。
#include "mistike_wuxiang_19.h"
using namespace souls19;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    auto target=[](){return make_pet(2,"对手",{10004,20017,20050,28858,14022},200,120,6000);};
    auto king=[](){return make_pet(3541,"魔灵王",{31536,29016,25878,31538,38372},500,150,6000);};
    // 高速移动不是回合效果，神秘守护是。先分别消强和断回合。
    for(int prep:{1,2}){
        auto a=king(); a.hp=1500;
        Match m(a,target());
        m.play(kPass,prep);
        if(prep==1) eq(31536,false,"已提速",2,m.level(1));
        m.play(0,kPass);
        eq(31536,false,"消强",0,m.level(1));
        eq(31536,false,"消强成功致怕",prep==1,m.status(1,6));
        eq(31536,false,"仅断回合回满",prep==2?6000:1500,m.hp(0));
    }
    for(int hp:{1500,6000}){
        auto a=king(); a.hp=hp;
        Match m(a,target());m.play(2,kPass);
        eq(25878,false,"回复半血",hp==1500?4500:6000,m.hp(0));
        for(int i=0;i<6;++i) eq(25878,false,"当前血低于对手强化翻倍",hp==1500?2:1,m.level(0,i));
    }
    for(int hp:{1999,2000}){
        auto a=king();a.hp=hp;
        Match m(a,target());m.play(3,1);
        eq(31538,false,"严格低于三分之一翻倍",hp==1999?5599:3800,m.hp(0));
        eq(31538,false,"先手封属当轮",0,m.level(1));
        m.play(kPass,1);eq(31538,false,"第二轮",0,m.level(1));
        m.play(kPass,1);eq(31538,false,"过期",2,m.level(1));
    }
    int hit=0;
    for(int seed=1;seed<=32;++seed){
        Match m(make_pet(3577,"英卡洛斯",{31844,26032,31845,31846,31847},500,150,6000),target(),seed);
        m.play(2,kPass);
        if(m.hp(1)<6000 && m.status(1))++hit;
    }
    eq(31845,false,"随机异常且有伤害",1,hit>0);
    {
        Match m(make_pet(4361,"洛基",{35828,35826,27942,27941,35831},500,150,6000),target());
        m.play(0,0);
        eq(35828,false,"先手挡拍打",6000,m.hp(0));
        eq(35828,false,"打中",1,m.hp(1)<6000);
        m.play(kPass,0);eq(35828,false,"过期受伤",1,m.hp(0)<6000);
    }
    {
        Match m(make_pet(4500,"武心婵",{36635,28327,36632,36633,28328},500,150,6000),target());
        for(int i=0;i<5;++i){
            m.play(i?kPass:2,0);
            eq(36632,false,"五轮挡红",6000,m.hp(0));
        }
        m.play(kPass,0);eq(36632,false,"第六轮受伤",1,m.hp(0)<6000);
    }
    {
        Match m(make_pet(4717,"尤纳斯",{37749,28941,28942,37750,37752},500,150,6000),target());
        m.play(3,kPass);
        eq(37750,false,"自身阵亡",0,m.hp(0));
        eq(37750,false,"固定伤害",5650,m.hp(1));
        m.play(11,-1);m.play(kPass,3);eq(37750,false,"接替免毒",0,m.status(0,1));
        m.play(kPass,3);eq(37750,false,"已耗尽",1,m.status(0,1));
    }
    return finish();
}
