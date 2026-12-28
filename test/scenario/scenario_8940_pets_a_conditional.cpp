// Unity 原件中需击败、先破罩、叠印记或对手配合才能触发的窗口。
// 字符串按时间顺序列受限(X)和可用(O)轮，单独列到期后的对照。
#include "pets_a_actions.h"
using namespace pets_a;
namespace {
ElfPet caster(int pet,int move,bool second,int soul=0,int atk=100) {
    return make_pet(pet,"施放",{move,10004,20521,20017,29149},second?100:600,atk,30000,
                    soul?official_mark(pet,soul):SoulMark{});
}
ElfPet target(int move) {
    return make_pet(4,"对方",{move,10004,10630,20017,20521},300,100,30000);
}
char speed(Match& b,int a=2) {
    int before=b.level(1); b.play(a,3);
    return b.level(1)==before?'X':'O';
}
void chance(bool late) {
    // 圣灵悲魂曲逐次掷 50%，固定同一组 32 个自然种子。每个有效轮必须有成功和失败。
    std::string got;
    for(int i=late?1:0;i<=(late?4:3);++i) {
        int blocked=0;
        for(int seed=1;seed<=32;++seed) {
            Match b(caster(5000,18006,late),target(10004),seed);
            for(int t=0;t<i;++t) b.play(t?2:0,!t&&late?2:1);
            blocked+=speed(b,i?2:0)=='X';
        }
        std::cerr<<"695 R+"<<i<<" blocked="<<blocked<<"/32\n";
        got+=blocked==0?'O':blocked==32?'!':'X';
    }
    result(695,late,"XXXO",got);
}
void kill(bool late) {
    for(int id:{1960,2426}) {
        auto foe=target(20017); foe.hp=5;
        auto q=lineup(foe);
        q[1]=target(id==1960?10063:16987);
        auto left=lineup(id==1960?caster(4622,37222,late):make_pet(3711,"圣光莫妮卡",{20017,10004,20521,29149,38319},late?100:600,300,30000,official_mark(3711,2492)));
        if(id==2426) left[0].elementalAttributes={88,20};
        // 圣光莫妮卡 S2-2：补位者须用本系攻击，否则宁界也能挡逍遥游，掩盖 2426 到期。
        if (id == 2426)
            q[1].elementalAttributes = {q[1].skills[0].element[0], q[1].skills[0].element[1]};
        // DES 487：四律 +4，高于光闪击 +3。保留原对攻，另用 +4 超限连爪走真正的后手窗。
        if (id==2426 && late) {
            Match fast(left,q);
            fast.play(2,4);
            fast.play(4,2);
            REQUIRE(fast.first()==0 && fast.hp(1)==0);
            fast.play(-1,11);
            std::string observed;
            for(int t=0;t<3;++t) {
                int hp=fast.hp(0);
                fast.play(-2,0);
                observed+=fast.hp(0)==hp?'X':'O';
            }
            REQUIRE(observed=="XOO");
            q[0].skills[2]=Skills(36245);
        }
        Match b(left,q);
        b.play(2,4); // 2492 首轮获得律，下一次选择时可用零 PP 第五技。
        b.play(id==1960?0:4,late?2:3);
        if (id==2426 && late) REQUIRE(b.first()==1);
        REQUIRE(b.hp(1)==0); b.play(-1,11);
        std::string seen;
        // 20521 沉默提升防御、特防（引擎槽2、3）。1960 三回合防消强，2426 初登场四道律耗半剩二。
        std::string want=id==1960?(late?"XXXO":"XXO"):(late?"XXO":"XO");
        for(size_t i=0;i<want.size();++i) {
            int hp=b.hp(0);
            b.play(-2,0);
            seen+=(id==1960?(b.level(0,2)>0 && b.level(0,3)>0):b.hp(0)==hp)?'X':'O';
        }
        result(id,late,want,seen);
    }
}
void respond(bool late) {
    for(int id:{1077,1165}) {
        auto p=id==1077?caster(3516,25872,late):caster(4861,38225,late);
        Match b(p,target(20050));
        b.play(2,0); // 免疫异常，触发未命中异常的后件。
        b.play(0,late?2:4);
        b.play(2,1);
        std::string seen;
        for(int t=0;t<(id==1077?3:2);++t) seen+=speed(b);
        // 地王 M4-4：只有拍打触发反控，异常被免后封两轮，高速移动不续封。
        result(id,late,id==1077?"XXO":"XO",seen);
        if(id==1077) {
            if(late) REQUIRE(speed(b)=='O');
            REQUIRE(speed(b)=='O');
        }
    }
    if (late) {
        Match after(caster(4861,38225,true),target(20017));
        after.play(0,2); // 光闪击在开窗前已经行动，不应倒查。
        result(1165,true,"O",std::string(1,speed(after)));
    }
    // 冥府真诰遇到万物苍生的免弱、免异常，弱化失败，只封下一轮。其余轮不再用技能续窗。
    Match x(caster(3516,29102,late),make_pet(4,"万物苍生",{22412,10004,10630,20017,20521},300,42000,30000));
    x.play(2,0);
    if(late) x.play(0,3);  // 高速移动先手，避免预先扣血。
    std::string seen;
    for(int t=0;t<3;++t) {
        int hp=x.hp(0), foe_hp=x.hp(1);
        x.play(t?-2:(late?2:0),1);
        // 沉默现在提升防御。后手吃到拍打可被1065完全回满，同时对方失去等量体力。
        // DES 313、319 和地王篇 M4-2：后手在循环前已用过一次，首两轮各有一张封攻票。
        seen+=(hp==x.hp(0) && foe_hp==x.hp(1))?'X':'O';
    }
    result(2320,late,late?"XXO":"OXO",seen);
}
void seal(bool late) {
    for(int id:{2343,2427}) {
        auto q=target(20017); q.hp=23000;
        if (id==2427 && late) {
            Match fast(caster(3711,38318,true,2492),q);
            fast.play(0,2);
            REQUIRE(fast.first()==0);
            std::string observed;
            for(int t=0;t<3;++t) observed+=speed(fast);
            REQUIRE(observed=="XOO");
            q.skills[2]=Skills(36245);
        }
        Match b(id==2343?caster(4800,38088,late):caster(3711,38318,late,2492),q);
        if(id==2343) b.play(4,4); // 乱武天傀三回合威怯，下一轮还剩两回合。
        std::string seen;
        if(late) b.play(0,2); else seen+=speed(b,0);
        if(id==2427 && late) REQUIRE(b.first()==1);
        for(int t=0;t<(late?3:2);++t) seen+=speed(b);
        result(id,late,"XXO",seen);
    }
}
void other(bool late) {
    // 三回合无视锁伤，对手每轮重施钢筋铁骨。附加 150 固伤在窗口外也不能掩盖红伤差。
    Match cap(caster(4676,24834,late,0,5000),target(21148));
    cap.play(2,0); cap.play(0,0);
    std::string seen;
    for(int t=0;t<(late?4:3);++t) {
        int hp=cap.hp(1); cap.play(1,0);
        seen+=hp-cap.hp(1)>430?'X':'O';
    }
    result(790,late,late?"XXXO":"XXO",seen);
    seen.clear();
    for(int delay:{1,2}) {
        Match lock(caster(4586,28535,late,2175),target(10488));
        lock.play(2,0); lock.play(0,late?2:1);
        if(delay==2) lock.play(-2,1);
        lock.play(-2,11); seen+=lock.front(1).at("slot")==0?'X':'O';
    }
    result(2088,late,"XO",seen);
    Match d(caster(4676,28808,late),target(27932));
    d.play(0,late?2:4); seen.clear();
    for(int i=0;i<(late?5:4);++i) {
        d.play(-2,0); seen+=d.level(1,4)<0?'X':'O';
    }
    result(1684,late,late?"XXXXO":"XXXO",seen);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(bool late:{false,true}) {
        respond(late); seal(late); other(late); kill(late); chance(late);
    }
    REQUIRE(failures==0);
}
