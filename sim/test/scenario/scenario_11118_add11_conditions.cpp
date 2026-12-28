// Check thresholds and expiration by repeating the opponent's original action.
#include "add11_match.h"
using namespace add11;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto star=build(3430,{25650,25649,31080,29448,31085});
    for(int hp:{853,854,855}){
        auto foe=plain();foe.hp=hp;
        Match m(star,foe);
        m.play(0,1);
        eq(11118,false,"魂歌严格高于对手",hp==853?2:1,m.level(0));
    }
    for(int hp:{256,257}){
        auto p=star;p.hp=hp;
        Match m(p,plain());
        m.play(0,1);
        eq(11118,false,"开局低于三成才秒杀",hp==256,m.hp(1)==0);
    }
    auto caster=sure(make_pet(2,"免疫",{20050,20017,20499,10004,24633},1,50,60000));
    auto green=build(3613,{28646,26131,32042,32044,37195});
    for(int hp:{441,442,443}){   // 完美觉醒种族值后体力上限 884
        auto p=green;p.hp=hp;
        Match m(p,caster);
        m.play(1,1);
        eq(11118,false,"永存半血等值不加倍",hp>442?2:1,m.level(0));
    }
    for(int t:{3,4}){
        // 2215 blocks drops from attribute moves. 14022 is an attack with a defense drop.
        auto striker=sure(make_pet(2,"破防对照",{14022,20017,14022,14022,14022},1,50,60000));
        Match m(green,striker);
        m.play(0,4);
        for(int i=1;i<t;++i)m.play(kPass,1);
        int slot=4;
        while(slot>1 && !pp(m,1,slot))--slot;
        REQUIRE(slot>1);
        m.play(kPass,slot);
        eq(11118,false,"解除弱化四轮后结束",t==3?0:-1,m.level(0,2));
        eq(11118,false,"反馈给无免弱的攻击方",t==3?-2:-1,m.level(1,2));
    }
    for(int t:{2,3}){
        Match m(green,caster);
        m.play(0,1);
        for(int i=1;i<t;++i)m.play(kPass,1);
        int pp0=pp(m,0,2);
        m.play(2,1);
        eq(11118,false,"第三轮回PP第四轮不回",t==2?pp0:pp0-1,pp(m,0,2));
    }
    auto king=build(3407,{25585,29361,25583,38407,38409});
    for(int slot:{0,1})for(int hp:{430,431}){   // 完美觉醒种族值后体力上限 861
        auto p=king;p.hp=hp;
        std::vector<BattleEvent> feed;
        Match m(p,caster);
        m.ctx().event_center_.set_delivery_sink(&feed);
        m.play(slot,1);
        int amount=0;
        for(auto& e:feed)if(e.type==EventType::EVENT_TAKE_DAMAGE&&e.target==1&&e.damage_kind==3)amount+=e.amount;
        eq(11118,false,"半血下吸取翻倍"+std::to_string(slot),hp==430?40000:20000,amount);
        m.ctx().event_center_.set_delivery_sink(nullptr);
    }
    for(bool noAttack:{false,true}){
        std::vector<BattleEvent> feed;
        Match m(star,caster);
        m.play(kPass,0);
        m.ctx().event_center_.set_delivery_sink(&feed);
        m.play(1,noAttack?1:3);
        bool broken=false;
        for(auto& e:feed)if(e.type==EventType::EVENT_BREAK&&e.target==1)broken=true;
        m.ctx().event_center_.set_delivery_sink(nullptr);
        eq(11118,noAttack,"神秘之影未触发则断回合",1,broken);
    }
    auto life=build(3613,{26130,26131,32042,32044,37195});
    Match penalty(life,caster);
    penalty.play(kPass,0);
    penalty.play(0,3);
    int before=penalty.level(1);
    penalty.play(kPass,1);
    eq(11118,false,"感染受免后首轮封属性",before,penalty.level(1));
    penalty.play(kPass,1);
    eq(11118,false,"感染受免后次轮封属性",before,penalty.level(1));
    // 地王 M4-4：只有首轮拍打被免控，封属两轮，后续高速移动不续封。
    for(int turn=4;turn<=6;++turn){
        penalty.play(kPass,1);
        eq(11118,false,"感染封属第"+std::to_string(turn)+"轮",std::min(6,before+2*(turn-3)),penalty.level(1));
    }
    return finish();
}
