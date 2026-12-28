#pragma once
// DES 323: a fraction must be broadcast as percentage damage, and the user recovers the full amount (glossary/01).
namespace add11 {
inline void ratios(){
    auto pet=build(3613,{37193,32042,26131,37194,37195});
    pet.hp=500;
    auto target=plain(2,1,50,600);
    target.hp=100;
    Match overkill(pet,target);
    overkill.play(0,1);
    eq(11114,false,"对手只剩100仍回最大体力四分之一",650,overkill.hp(0));
    for(int id:{3407,3467,3488,3613}){
        auto& list=pools.at(id);
        for(int i=0;i<int(list.size());++i){
            int k=list[i];
            if(k!=25585&&k!=29361&&k!=31273&&k!=29402&&k!=26131&&k!=37193&&k!=37194&&k!=37195)continue;
            auto hero=build(id,loadout(list,i));
            auto foe=plain(2,1,50,60000);
            std::vector<BattleEvent> feed;
            Match m(hero,foe);
            m.ctx().event_center_.set_delivery_sink(&feed);
            m.play(fifth(k)?4:0,1);
            m.ctx().event_center_.set_delivery_sink(nullptr);
            int amount=0;
            for(auto& e:feed)if(e.type==EventType::EVENT_TAKE_DAMAGE&&e.target==1){
                std::cerr<<"RATIO "<<k<<" kind="<<e.damage_kind<<" amount="<<e.amount<<std::endl;
                if(e.damage_kind==2||e.damage_kind==3)amount+=e.amount;
            }
            eq(11114,false,"比例吸取"+std::to_string(k),k==37193||k==37194?15000:20000,amount);
        }
    }
}
}
