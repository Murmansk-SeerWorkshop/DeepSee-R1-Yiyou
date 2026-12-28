// Unity 原件。用下一次正常命中、回复、主动换人或强化确认窗口确实到期。
#include "pets_a_actions.h"
using namespace pets_a;
namespace {
ElfPet hero(int id,int move,bool late,int atk=100) {
    return make_pet(id,"施放",{move,10004,20521,10630,10488},late?120:600,atk,30000);
}
ElfPet foe(int move) {
    return make_pet(4,"对方",{move,10004,10630,20017,11668},300,100,30000);
}
void bypass(bool late) {
    for(int id:{750,1508}) {
        Match b(hero(4125,id==750?30749:34590,late,2500),foe(id==750?21148:28527));
        b.play(2,0);
        int hp=b.hp(1); b.play(0,2);
        int damage=hp-b.hp(1);
        hp=b.hp(1); b.play(1,0);
        int next=hp-b.hp(1);
        std::cerr<<id<<" damage "<<damage<<" then "<<next<<"\n";
        const int limit=id==750?280:0;
        result(id,late,late?"OO":"XO",std::string(damage>limit?"X":"O")+(next>limit?"X":"O"));
    }
    Match b(hero(5000,20498,false),foe(10004)); // 后手由对手 +3 制造，随后用速度争先。
    b.play(0,late?2:1);
    std::string got;
    for(int n=0;n<(late?3:2);++n) {
        int hp=b.hp(0); b.play(3,1);
        got+=b.hp(0)==hp?'X':'O';
    }
    result(52,late,late?"XXO":"XO",got);
}
void relay(bool late) {
    Match b(hero(4676,37510,late),foe(20017));
    b.play(0,late?2:0);
    REQUIRE(b.hp(0)==0);
    std::string got;
    if(!late) got+=b.level(1)==0?'X':'O';
    b.play(11,-1);
    for(int n=0;n<(late?3:2);++n) {
        int before=b.level(1); b.play(0,3);
        got+=b.level(1)==before?'X':'O';
    }
    result(2213,late,late?"OOO":"XOO",got); // 官方 2213 只给盾罩，不封属性技。先手自爆后战斗阶段中断，对手当回合没出手
    Match d(hero(4600,28586,late),foe(11668));
    d.play(0,late?2:3); d.play(2,0); d.play(2,0);
    int hp=d.hp(0); d.play(2,0);
    result(1388,late,"O",d.hp(0)<hp?"O":"X"); // 破罩当轮为一轮，不能顺延到下一轮
}
void healBlock(bool late) {
    auto q=make_pet(3637,"斗志激昂",{26195,10004,10630,20027,11668},300,110,900);
    q.hp=400;
    Match b(hero(4586,28535,late,30),q);
    b.play(2,0); b.play(0,late?2:3);
    // 只测斗志激昂挡下吸取的后件，空过避免再吸取。
    if(late) b.play(-2,3);
    std::string got;
    for(int n=0;n<2;++n) {
        int hp=b.hp(1); b.play(-2,3);
        got+=b.hp(1)>hp?'O':'X';
    }
    result(2093,late,"XO",got);
}
void protect(bool late) {
    // 821 三回合，后手明文另延长一轮。刺身撞击提供可断的五回合附伤。
    std::string seen;
    for(int delay:late?std::array{4,5}:std::array{2,3}) {
        Match b(hero(3550,25898,late),foe(37090));
        b.play(0,late?2:1);
        for(int i=1;i<delay;++i) b.play(4,1);
        b.play(2,0);
        b.play(2,1);
        seen+=b.level(0,2)>2 && b.level(0,3)>2?'X':'O';
    }
    result(821,late,"XO",seen);
}
void passive(bool late) {
    // 无为 3 限未用技能，速度两档，双方无可供排序的两次技能。
    std::string got;
    for(int delay:{1,2}) {
        auto p=make_pet(4661,"无为",{37458,28780,28781,37459,37460},late?100:500,100,30000,
                        official_mark(4661,2260));
        Match b(p,foe(21749));
        b.play(-2,0);
        REQUIRE(b.status(0,2));
        if(delay==2) b.play(-2,1);
        b.play(-2,11);
        got+=b.front(1).at("slot")==0?'X':'O';
    }
    result(2190,late,"XO",got);
}
void noAttack(bool late) {
    Match b(hero(3516,25872,late),foe(20050));
    b.play(2,0); b.play(0,3);
    int before=b.level(1); b.play(2,3);
    // 地王 M4-4：高速移动不是攻击，连续三次各 +2，第四次已到上限。
    result(1077,late,"O",b.level(1)>before?"O":"X");
    before=b.level(1);
    b.play(2,3);
    REQUIRE(b.level(1)==before+2);
    for(int i=0; i<(late?3:2); ++i) b.play(-2,-2);
    b.play(-2,3);
    REQUIRE(b.level(1)==6);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(bool late:{false,true}) {
        bypass(late); relay(late); healBlock(late); protect(late); noAttack(late); passive(late);
    }
    REQUIRE(failures==0);
}
