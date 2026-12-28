// 实测：未消除不补，消除后异常未生效才补。
// 效果模板取自 effect_info，数值取自 moves，未触发、吸取见词条319、323。
// 双方提交完整动作，读取公开面板。基准技能、免疫和属性变化都用官方招式。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
constexpr int pass = kPass;
ElfPet fighter(int move, int speed=700, int atk=120, int id=2, int mark=0) {
    return sure(make_pet(id,"试招",{move,kUp,kHit,20027,22240},speed,atk,60000,
                          mark ? official_mark(id,mark) : SoulMark{}));
}
ElfPet emperor() { return fighter(20950,100,100,3550,1128); }
void see(int id,int move,const char* what,int want,int got) {
    eq(id,false,std::to_string(move)+" "+what,want,got);
}
void replenishment() {
    for(int move:{20608,30676,37641,38250,37834}) {
        bool purge=move==37641||move==38250||move==37834;
        auto a=fighter(move);
        Match b(a,plain());
        b.play(1,1);
        b.play(0,pass);
        auto panel=b.front(0);
        for(int slot:{0,1}) {
            auto k=panel["skills"][slot];
            // 时点一览 §5.1：自然扣 PP 在行动结束时，晚于本招补 PP，本招少 1 点
            see(purge?1974:87,move,"回满后只扣本次",k["maxPp"].get<int>()-(slot==0),k["pp"]);
        }
    }
    {
        auto a=make_pet(4500,"武心婵",{36632,36633,36634,28327,28328},500,150,6000,official_mark(4500,2115));
        auto f=make_pet(3,"对手",{14022,24515,10004,20017,20027},200,150,12000);
        Match b(a,f); b.play(pass,0); b.play(pass,1); b.play(pass,2); b.play(4,pass);
        // 时点一览 §5.1：自然扣 PP 在行动结束时，晚于本招补 PP
        see(87,28328,"解封白鳞后回满第五再扣本次",0,b.front(0)["skills"][4]["pp"]);
        see(1995,28328,"全属性下降",-12,level_sum(b,1));
    }
    for(int move:{30469,14843}) {
        auto f=plain(); f.hp=1;
        Match b(fighter(move,700,1000,move==30469?3311:2),f);
        b.play(0,pass);
        see(523,move,"击败",0,b.hp(1));
        see(523,move,"行动结束攻击提升",1,b.level(0,0));
    }
    for(int move:{34901,32095}) {
        auto a=fighter(move,700,1000); a.hp=10000;
        Match b(a,plain()); b.play(0,pass);
        see(1249,move,"有红伤",1,b.hp(1)<60000);
        see(1249,move,"恢复本击一半", (60000-b.hp(1))/2,b.hp(0)-10000);
    }
    for(int move:{35070,11703}) {
        auto a=fighter(move,700,1000);
        Match full(a,plain()); a.hp=6000; Match low(a,plain());
        full.play(0,pass); low.play(0,pass);
        see(100,move,"低血时威力高于满血",1,low.hp(1)<full.hp(1));
    }
}
void heal() {
    for(auto [id,move]:std::vector<std::pair<int,int>>{
        {679,27621},{905,30569},{1199,31212},{1361,34098},{1675,36858},{1576,29111}}) {
        for(bool med:{false,true}) {
            auto f=fighter(20027,100); f.hp=12000;
            Match b(fighter(move,2000),f);
            b.ctx().seerRobot[1].medicines={{300751,1}};
            if(id==905||id==1199||id==1675) b.play(pass,1);
            b.play(0,pass);
            if(id==1576) {
                see(id,move,"消耗全部体力",0,b.hp(0));
                if(b.hp(0)==0) b.play(11,-1);
            }
            int before=b.hp(1);
            if(med) {
                b.submit_operation(0,Action::NONE,0);
                b.submit_operation(1,Action::USE_MEDICINE,0);
                b.drive();
            } else b.play(pass,0);
            see(id,move,med?"急救包可用":"栖息受限",med?330:0,b.hp(1)-before);
        }
    }
    for(int move:{27020,27437,27497,27549,27752,28360,29188}) {
        Match b(fighter(move),emperor()); b.play(0,pass);
        see(1531,move,"御免粉，只有神罚追加，真血神湮原生真伤",move==27020?300:move==29188?12000:0,60000-b.hp(1));
    }
    for(int move:{38074,38393,28506}) {
        auto a=fighter(move); a.hp=40000;
        Match b(a,emperor()); b.play(pass,0);
        see(2171,move,"弱化生效",1,b.level(0,0)<0);
        int before=b.hp(0); b.play(0,pass);
        // glossary/01 吸取体力：被免疫也按应吸的量回。2171 两级弱化各 45／60，1540 固定 200。
        see(move==28506?1540:2171,move,"固定吸取被免疫照回",move==38074?90:move==38393?120:200,b.hp(0)-before);
    }
    for(int move:{38437,37167}) {
        auto a=fighter(move); a.hp=20000;
        Match b(a,plain()); b.play(0,pass);
        see(1885,move,"按比例吸取",20000,b.hp(0)-20000);
    }
    for(int move:{29056,27907}) {
        Match b(fighter(move),plain()); b.play(0,pass);
        see(1785,move,"满血照吸三分之一",40000,b.hp(1));
    }
    for(int move:{37211,37824}) {
        auto a=lineup(fighter(move)); a[1].hp=12000;
        Match b(a,lineup(emperor())); b.play(0,pass); b.play(11,11);
        see(2121,move,"御免疫后换人仍吸取三成",21000,b.hp(1));
        see(2121,move,"接替者先受帝君之罚再实收",11000,b.hp(0));
    }
}
void fallback() {
    for(int move:{38275,38392,37834,38261}) {
        Match b(fighter(move),fighter(15648,100));
        b.play(pass,0);
        int before=b.hp(0);
        b.play(0,pass);
        see(2269,move,"闪光次元击挡住首发招式",60000,b.hp(1));
        b.play(pass,2);
        see(2269,move,"补偿免下一击",before,b.hp(0));
        b.play(pass,2);
        see(2269,move,"只免一次",1,b.hp(0)<before);
    }
    for(int move:{37930,35613}) {
        Match b(fighter(move),fighter(20017,100));
        b.play(0,0);
        see(1756,move,"无回合可断不封属",2,b.level(1));
    }
    // 先手不满足“后出手时”。后手在蓓丽安特星执下，害怕被转化为星赐。
    for(int mode:{0,1,2,3}) {
        auto f=mode==2?fighter(20017,500,100,4643,2234):fighter(20017,500);
        if(mode==2) f.resistance.setControlSlot(0,6,1);
        if (mode==0) f=fighter(33493,500);
        Match b(fighter(33493,mode==0?900:200),f);
        b.play(0,mode==3?4:mode==0?0:1);
        see(1092,33493,"同为负先制时按速度定先后",mode!=0,b.first());
        if(mode==2) see(1092,33493,"星赐已转化",1,b.status(1,33));
        see(1092,33493,"先手、转化、免疫均补三分之一",mode!=1,b.hp(1)<40000);
    }
    Match late(fighter(30898,100),fighter(kHit,500));
    late.play(0,1); late.play(2,2);
    see(1201,30898,"后手未触发则次轮获得先制",0,late.first());
    for(int move:{27020,27497}) {
        Match b(fighter(move),plain()); b.play(0,pass);
        see(1531,move,"正常固伤",300,60000-b.hp(1));
    }
}

void windows() {
    for(int move:{22638,21631}) for(bool leave:{false,true}) {
        Match b(fighter(move),fighter(kHit,100));
        b.play(0,1); b.play(leave?11:pass,0);
        see(190,move,"受击消强只在施放者留场时有效",leave?2:0,b.level(1));
    }
    for(int move:{34898,31567}) for(bool leave:{false,true}) {
        Match b(fighter(move),plain());
        b.play(0,pass); b.play(leave?11:pass,pass); b.play(pass,11);
        see(883,move,"换人后削上限归属",leave?30000:27000,b.front(1)["maxHp"]);
    }
    for(int move:{29215,26203}) {
        Match b(fighter(move),fighter(20017,100));
        b.play(0,pass); b.play(11,0);
        see(1311,move,"施放者退场不再压制属性招",0,b.level(1,0));
    }
    for(int move:{38173,26767}) {
        Match b(fighter(move),fighter(kHit,100));
        b.play(0,pass); b.play(11,0);
        see(1372,move,"施放者退场不再反控",0,b.status(1));
    }
    for(int move:{27498,27796}) {
        Match b(fighter(move),fighter(kHit,100));
        b.play(0,2);
        see(580,move,"受到红伤有反馈",1,b.hp(1)<60000);
        auto hp=b.hp(1); b.play(11,2);
        see(580,move,"换人后不再反馈",hp,b.hp(1));
    }
    for(int move:{34897,34610}) {
        Match b(fighter(move),plain());
        b.play(0,pass); int first=60000-b.hp(1);
        b.play(0,pass); int next=60000-first-b.hp(1);
        see(1155,move,"连续使用增伤",1,next>first+2000);
        b.play(1,pass); int hp=b.hp(1); b.play(0,pass);
        see(1155,move,"间隔其他技能从首档重计",1,hp-b.hp(1)<first+500);
    }
    for(int move:{27723,28755}) {
        auto f=fighter(12987,100); f.skills[3]=Skills(10063);
        Match b(fighter(move),sure(f));
        b.play(1,4); b.play(0,pass); b.play(pass,0); b.play(pass,3);
        see(1683,move,"断回合后可清强化",0,b.level(0));
    }
    for(int move:{29188,29171}) {
        auto f=fighter(12987,100); f.skills[3]=Skills(37327);
        Match b(fighter(move),sure(f)); b.play(0,pass);
        if (move==29171) b.play(pass,pass); // 917 的麻痹解除后再断，仍在四轮期内。
        int hp=b.hp(0); b.play(pass,0);
        see(1932,move,"时空漩涡实际打出",1,b.hp(0)<hp);
        b.play(pass,3);
        see(1932,move,"断回合后中毒",1,b.status(0,1));
    }
    for(int move:{37810,28056}) {
        auto a=fighter(move,700,120,move==37810?3886:2);
        a.hp=12000;
        Match b(a,plain()); b.play(0,pass); b.play(pass,pass);
        if(move==28056) b.play(pass,pass);
        see(1139,move,"自身异常结束回满",60000,b.hp(0));
    }
    for(int move:{28702,36900}) {
        Match b(fighter(move,700,120,move==28702?4633:2),plain());
        b.play(1,pass); b.play(0,pass);
    // 克劳里菲 M1-2，实测：28702 造成百分比伤害，36900 不变。
        see(812,move,"两段速度回合末上限",move==28702?60000:48000,b.front(1)["maxHp"]);
    }
    for(int move:{31143,31409}) {
        // 实测：下次自身技能含属性技，两种载体都应在第二轮消耗。
        Match b(fighter(move),plain()); b.play(0,pass);
        int hp=b.hp(1); b.play(1,pass);
        see(1240,move,"属性招已附伤",20000,hp-b.hp(1));
        hp=b.hp(1); b.play(2,pass);
        see(1240,move,"下一击不再附伤",0,hp-b.hp(1)>=20000);
    }
    for(int move:{37514,38329}) {
        Match b(fighter(move),plain()); b.play(0,pass);
        see(2218,move,"星赐",1,b.status(0,33));
        see(2218,move,"星哲",1,b.status(0,34));
    }
    for(int move:{34694,36704}) {
        Match b(fighter(move,150,1000),fighter(20017,500));
        b.play(pass,0); b.play(0,0);
        see(539,move,"对方强化后获得先制",0,b.first());
    }
    for(int move:{34698,13068}) {
        auto a=fighter(move); a.skills[3]=Skills(37327);
        Match b(sure(a),fighter(move==34698?20011:20064,100));
        b.play(3,0); int defense=move==34698?2:3;
        see(188,move,"异常前置成立",1,b.status(1,1));
        see(188,move,"相应防御已提升",2,b.level(1,defense));
        b.play(0,pass);
        see(188,move,"清相应防御",0,b.level(1,defense));
    }
    for(int move:{27395,30894}) {
        Match b(fighter(move,700,1000),fighter(kHit,100,8000));
        b.play(0,0);
        see(1754,move,"破盾",0,b.front(0)["shield"]);
        auto hp=b.hp(1); b.play(2,pass);
        int one=hp-b.hp(1); hp=b.hp(1); b.play(2,pass);
        see(1754,move,"只翻倍下一次",1,one>(hp-b.hp(1))*3/2);
    }
}
void additional() {
    for(int move:{25898,28829}) for(int atk:{1200,2500}) {
        Match b(fighter(move),fighter(kHit,100,atk),1);
        b.play(0,0);
        see(1300,move,"按减伤后实际受到的伤害判定异常",atk==2500,b.status(1));
    }
    for(int move:{37218,38478}) {
        auto a=make_pet(4622,"希拓",{move,10008,14022,20027,37222},600,150,60000);
        auto f=make_pet(3550,"帝君",{28469,30350,10004,20017,31582},200,150,12000,official_mark(3550,1128));
        auto squad=lineup(f);
        squad[1]=squad[2]=PetFactory::create_empty_pet();
        Match b(lineup(sure(a)),squad);
        b.play(2,0); b.play(pass,1); b.play(0,pass);
        see(2126,move,"无效时清强",0,b.level(1,2)); b.play(1,2);
        see(2126,move,"末位帝君免断仍先手",1,b.first());
    }
    for(int mark:{1935,1780}) {
        auto a=fighter(kHit,700,120,4184,mark); a.hp=20000;
        auto f=fighter(kHit,100); f.hp=500;
        Match b(a,f); b.play(pass,0);
        see(mark,kHit,"次元领域受击吸取残血",0,b.hp(1));
        // 对手只剩 500 也按最大体力 60000 的 1/3 回，扣掉本回合挨的一下。
        see(mark,kHit,"残血也回满三分之一",1,b.hp(0)>39000 && b.hp(0)<=40000);
    }
    for(int move:{38420,29440}) {
        Match b(fighter(move),fighter(29371,100));
        b.play(pass,0);
        see(2492,move,"对方有等量盾罩",15600,b.front(1)["cover"]);
        b.play(0,1);
        see(2492,move,"盾罩相等时封属性技能",0,b.level(1));
    }
    for(int move:{37356,38220}) {
        Match b(fighter(move,10000,20),plain());
        b.play(0,pass); int first=60000-b.hp(1);
        b.play(11,pass); b.play(10,pass); int hp=b.hp(1);
        b.play(0,pass);
        see(1574,move,"每次使用跨换人累加",1,hp-b.hp(1)>first+400);
    }
    for(int move:{28883,21425}) {
        auto a=fighter(move,100);
        auto f=fighter(16888,700,1000);
        Match b(a,f);
        b.play(0,0);
        for(int i=1;i<(move==28883?3:5);++i)b.play(pass,pass);
        auto hp=b.hp(0); b.play(pass,2); int last=hp-b.hp(0);
        hp=b.hp(0); b.play(pass,2);
        see(156,move,"后手施放末轮仍压制物攻",1,hp-b.hp(0)>last*3/2);
    }
    for(int move:{29056,29247}) {
        Match b(fighter(move),fighter(37327,100)); b.play(4,pass); b.play(0,pass);
        if(move==29056) see(1414,move,"断掉自身免反不跳过同招吸取，沉默再扣八分之一",32500,b.hp(1));
        else {
            see(1414,move,"断掉自身免反后双方附加异常",1,b.status(1,30) && b.status(0,30));
            b.play(pass,0);
            see(1414,move,"同招1932免反中毒",1,b.status(1,1) && !b.status(0,1));
        }
    }
    {
        auto a=fighter(34461); a.hp=10000;
        Match b(a,plain()); b.play(0,pass);
        see(1423,34461,"无回合可断不恢复",10000,b.hp(0));
    }
    {
        Match b(fighter(36163),plain()); b.play(0,pass);
        see(1864,36163,"无强化可消不补自身异常",0,b.status(0,15));
    }
    {
        Match b(fighter(36066,100),fighter(kHit,700)); b.play(0,2); b.play(pass,1);
        see(1459,36066,"后手补封属",0,b.level(1));
    }
    {
        Match b(fighter(29371),fighter(kHit,100,300));
        b.play(pass,2); b.play(0,pass);
        see(2494,29371,"首用已受击，消耗敌方体力",1,b.hp(1)<60000);
        see(2495,29371,"前一轮受到红伤不授盾",0,b.front(0)["shield"]);
    }
}
}
int main() {
    scenario::ScenarioBattle::fixed_anomaly_rounds = 2;   // 固定时间线
    REQUIRE(PetFactory::initialize_runtime_data());
    replenishment(); heal(); fallback(); windows(); additional();
    return finish();
}
