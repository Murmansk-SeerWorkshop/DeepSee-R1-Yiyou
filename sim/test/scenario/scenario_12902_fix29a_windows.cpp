// 词条319、323。所有前置用正式动作建立，以血量、能力、异常检验。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
ElfPet caster(int move, int speed=700, int hp=60000) {
    return sure(make_pet(2,"施放方",{move,37327,20017,10004,22240},speed,60,hp));
}
ElfPet guard() {
    return sure(make_pet(3550,"天启帝君",{10004,20017,28858,20050,28885},180,150,30000,
                         official_mark(3550,1128)));
}
void no_hit() {
    {
        auto a=caster(38597); a.hp=12000;
        Match b(a,plain()); b.play(0,kPass);
        int old=b.hp(0);
        b.play(kPass,kPass);
        eq(2560,false,"次轮待机不回血",0,b.hp(0)-old);
    }
    {
        Match b(caster(25670),plain()); b.play(0,kPass);
        b.play(kPass,kPass);
        eq(1181,false,"窗口次轮待机不降全属性",0,level_sum(b,1));
    }
    {
        Match b(caster(27829),plain()); b.play(0,kPass);
        int pp=b.front(1)["skills"][0]["pp"];
        b.play(kPass,kPass);
        eq(1766,false,"窗口次轮待机首槽PP不变",pp,b.front(1)["skills"][0]["pp"]);
    }
    {
        Match b(caster(36297),plain()); b.play(0,kPass);
        int old=b.hp(1);
        b.play(kPass,kPass);
        eq(1255,false,"次轮没用技不附伤",0,old-b.hp(1));
    }
    {
        Match b(caster(27557),plain()); b.play(0,kPass);
        int old=b.hp(1);
        b.play(kPass,kPass);
        eq(1612,false,"次轮没受伤补三百固伤",300,old-b.hp(1));
    }

    {
        auto a=caster(37249); a.skills[2]=Skills(20050);
        Match b(a,caster(20050,100)); b.play(2,0); b.play(0,kPass);
        eq(1582,false,"双方免疫都未烧伤，补三百盾",300,b.front(0)["shield"]);
    }
    {
        auto a=caster(34320); a.hp=20000;
        Match b(a,plain()); b.play(0,kPass);
        eq(1570,false,"体力较低不申报，补三分之一",1,b.hp(1)<=40000);
    }
    {
        auto a=make_pet(3164,"消强",{10004,20017,22240,20027,37327},700,150,60000,official_mark(3164,808));
        Match b(a,plain()); int old=b.hp(1);
        b.play(kPass,kPass);
        eq(808,false,"没有强化可消也补固伤",300,old-b.hp(1));
    }
    {
        Match b(caster(26346),plain());
        b.play(0,kPass);
        eq(1376,false,"自身属性招，没用攻击补三分之一吸取",40000,b.hp(1));
        b.play(kPass,kPass);
        eq(1376,false,"没出招不吸取",40000,b.hp(1));
        b.play(2,kPass);
        eq(1376,false,"再次使用属性技仍吸取",20000,b.hp(1));
    }
    {
        Match b(caster(27327),plain());
        b.play(0,kPass);
        int zero=0;
        auto panel=b.front(1);
        for(auto& sk:panel["skills"]) if(sk["pp"]==0)++zero;
        eq(1457,false,"开窗为属性技，不清PP",0,zero);
    }
    {
        Match b(caster(36662),plain());
        b.play(0,kPass);
        int old=level_sum(b,0);
        b.play(kPass,kPass);
        eq(1676,false,"次轮没用技不强化",0,level_sum(b,0)-old);
    }
    // 曲径通幽四轮，神秘守护挡中毒。只扣药品或正常换宠，不应再吸取。
    for (bool switch_out:{false,true}) {
        auto a=caster(28146);
        a.hp=10000;
        Match b(a,caster(20050,100));
        b.ctx().seerRobot[0].medicines={{300751,1}};
        b.play(kPass,0);
        b.play(0,kPass);
        const int self=b.hp(0),foe=b.hp(1);
        eq(1814,false,"首轮已吸取",45000,foe);
        if(switch_out) {
            b.play(11,kPass);
            eq(1814,false,"换上接替者",3,b.front(0)["id"]);
        } else {
            b.submit_operation(0,Action::USE_MEDICINE,0);
            b.submit_operation(1,Action::NONE,0);
            b.drive();
            eq(1814,false,"急救包只回330",330,b.hp(0)-self);
        }
        eq(1814,false,"换宠或用药都不吸取",foe,b.hp(1));
    }
    {
        auto a=caster(28146),enemy=caster(20050,100);
        a.hp=10000;
        enemy.skills[1]=Skills(37589);
        Match b(a,sure(enemy));
        b.play(kPass,0);
        b.play(0,1);
        eq(1814,false,"艾里逊之怒已施加害怕",1,b.status(0,6));
        int old=b.hp(1);
        b.play(2,kPass);
        eq(1814,false,"被控没有提速",0,b.level(0));
        eq(1814,false,"被控已选招仍不吸取",old,b.hp(1));
    }
    // 神秘守护强制主支不落地。窗口第二轮待机，第三轮真用招，比较两次面板。
    for (int move : {38597,25670,27829,36297,27327,36662,28146}) {
        auto a=caster(move);
        a.hp=10000;
        Match b(a,caster(20050,100));
        b.play(kPass,0);
        b.play(0,kPass);
        auto left=b.front(0),right=b.front(1);
        b.play(kPass,kPass);
        for (int i : {0,1}) {
            auto before=i?right:left;
            auto after=b.front(i);
            for (auto field : {"hp","levels","skills"})
                eq(move,false,std::string("待机不结算 ")+field,1,before[field]==after[field]);
        }
        int self=b.hp(0),foe=b.hp(1),up=level_sum(b,0),down=level_sum(b,1);
        b.play(move==27327?3:4,kPass); // 光之结界不改变六项等级
        if(move==38597) eq(2560,false,"出招未控回复三分之一",20000,b.hp(0)-self);
        if(move==25670) eq(1181,false,"出招未控六项各降一级",-6,level_sum(b,1)-down);
        if(move==27829) for(int i=0;i<5;++i)
            eq(1766,false,"出招未控逐槽扣两点",right["skills"][i]["pp"].get<int>()-2,b.front(1)["skills"][i]["pp"]);
        if(move==36297) eq(1255,false,"出招未控补三分之一",20000,foe-b.hp(1));
        if(move==36662) eq(1676,false,"出招未控全属性各增一",6,level_sum(b,0)-up);
        if(move==28146) {
            eq(1814,false,"出招未控吸取四分之一",15000,foe-b.hp(1));
            eq(1814,false,"吸取等量回复",15000,b.hp(0)-self);
        }
        if(move==27327) {
            int cleared=0;
            auto panel=b.front(1);
            for(auto& skill:panel["skills"]) cleared+=skill["pp"]==0;
            eq(1457,false,"攻击未控恰好清一槽",1,cleared);
        }
    }
    {
        Match b(caster(37509),caster(20050,100));
        b.play(kPass,0);
        b.play(0,kPass);
        int old=b.hp(0);
        b.play(kPass,3);
        eq(2212,false,"疲惫被免疫抵挡本次攻击",old,b.hp(0));
    }
    {
        Match b(caster(27723),caster(20050,100));
        b.play(kPass,0);
        b.play(0,kPass);
        int old=b.hp(0),foe=b.hp(1);
        b.play(kPass,3);
        eq(1727,false,"免疫下次红伤",old,b.hp(0));
        eq(1727,false,"同时反弹对手受到伤害",1,b.hp(1)<foe);
    }

    for(int move:{28193,36981}) {
        Match b(caster(move),plain());
        b.play(0,kPass);
        // 实测，未出攻击不补降。
        if(move==28193)eq(1322,false,"未攻击，六项保持不变",0,level_sum(b,1));
        else eq(1617,false,"未受击，全属性提升一级",6,level_sum(b,0));
    }
    {
        Match b(caster(34733),plain()); b.play(0,kPass);
        int before=b.hp(1);
        b.play(kPass,kPass);
        eq(1195,false,"次轮没挨打仍补二百固伤",200,before-b.hp(1));
    }
    {
        Match b(caster(27444),plain()); b.play(0,kPass);
        eq(1599,false,"没挨打补麻痹",1,b.status(1,0));
    }
    {
        Match b(caster(28793),plain()); b.play(0,kPass);
        eq(1102,false,"没使用属性招，扣三分之一上限",40000,b.front(1)["maxHp"]);
    }
    {
        auto a=caster(37261); a.hp=10000;
        Match b(a,plain()); b.play(0,kPass);
        eq(2060,false,"未用属性招补三分之一",30000,b.hp(0));
    }
    {
        // 1300：没受过攻击、红伤不超过 280 时整句不触发（Fight Lab 天启帝君篇实机），神秘守护还在。
        Match b(caster(28829),caster(20050,100));
        b.play(kPass,0); b.play(0,kPass); b.play(1,kPass);
        eq(28829,false,"没受攻击不断回合，神秘守护挡住中毒",0,b.status(1,1));
    }
    for(int move:{26011,28298,26518,28507,29351}) {
        auto a=caster(move);
        Match b(a,caster(20050,100));
        b.play(kPass,0);
        b.play(0,kPass);
        b.play(1,kPass);
        eq(move,false,"前置未满足，神秘守护已断，剧毒拍打中毒",1,b.status(1,1));
    }
    for(auto [pet,mark]:std::vector<std::pair<int,int>>{{3270,883},{3439,1040}}) {
        auto a=sure(make_pet(pet,"非满体",{37327,20017,10004,22240,20027},700,150,60000,official_mark(pet,mark)));
        a.hp=5000;
        Match b(a,caster(20050,100)); b.play(kPass,0); b.play(0,kPass);
        eq(mark,false,"非满体也触发未成功补断",1,b.status(1,1));
    }
}
void fixed() {
    {
        Match b(caster(37824),caster(29371,100));
        b.play(kPass,0);
        b.play(kPass,0);
        eq(2121,false,"两轮白皑之纷争累积护罩",31200,b.front(1)["cover"]);
        b.play(0,kPass);
        eq(2121,false,"本轮仅吸一次，护罩吸收三成",13200,b.front(1)["cover"]);
        eq(2121,false,"护罩足额，体力不变",60000,b.hp(1));
        b.play(kPass,kPass);
        eq(2121,false,"次轮延续耗尽护罩后实扣四千八",55200,b.hp(1));
    }
    for(int move:{19556,35908,36665,28006}) {
        auto a=caster(move); a.hp=25000;
        // glossary/01 吸取体力：被免疫照回。923 要先出手，对手得真出招才比得出先后。
        // 帝君之援只在登场当回合先制 +1，先空过一轮。
        Match b(a,guard()); if(move==28006)b.play(kPass,kPass);
        b.play(0,move==28006?1:kPass);
        eq(move,false,"御免疫固定吸取照回",move==19556?25250:25200,b.hp(0));
    }
    for(auto [pet,mark]:std::vector<std::pair<int,int>>{{3050,735},{2999,701}}) {
        auto a=make_pet(pet,"魂印吸取",{10004,20017,22240,20027,37327},700,150,60000,official_mark(pet,mark));
        a.hp=10000;
        Match b(a,guard()); b.play(kPass,kPass);
        eq(mark,false,"御免疫魂印固定吸取照回",mark==735?10150:10200,b.hp(0));
    }
    {
        auto a=caster(36905); a.hp=15000;
        Match b(a,plain()); b.play(0,kPass);
        eq(819,false,"未受攻击伤害恢复速度的一半",15350,b.hp(0));
    }
    {
        auto a=caster(18228); a.hp=15000;
        auto f=plain(); f.hp=1;
        Match b(a,f); b.play(0,kPass); b.play(-1,11);
        eq(840,false,"击败后接替者失去三分之一",20000,b.hp(1));
        eq(840,false,"在场者收到等量",25000,b.hp(0));
    }
    {
        auto a=caster(27771);
        Match b(a,plain()); b.play(0,kPass);
        int hp=b.hp(1); b.play(kPass,kPass);
        eq(1462,false,"没使用技能不产生附伤",hp,b.hp(1));
    }
}
}
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    no_hit(); fixed();
    return finish();
}
