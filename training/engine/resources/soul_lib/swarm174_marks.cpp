// effect_icon 1939、1904、1836、1685。只在出战时挂载，不公开阈值、PP 排名或未消费的次数。
#include "pets_a_stage.h"
#include "../moves_lib/add09_carrier.h"

namespace {
using C=BattleContext*;
using A=const SoulNodeArgs&;
using N=NumericalPropertyIndex;
constexpr auto ok=EffectResult::kOk;
enum Key {
    fearThreshold=1740001, killSpent=1740002, giantEnd=1740003,
    thornLost=1740004, thornSlot=1740005, thornRound=1740006,
    seaPriority=1740007, seaLow=1740008, seaHigh=1740009
};
const auto& row(C c,int s){return c->getPet(s).soulMark.args.owned_int_args;}
bool used(C c,int s){return c->skill_use_seq[s]>c->ws.skill_use_seq_round_start[s];}
bool attack(C c,int s){return c->ws.skill_type_view[s]!=int(SkillType::Attribute);}
bool abnormal(C c,int s){
    for(int i=0;i<kOfficialAbnormalStatusSlotCount;++i)
        if(g_core->has_active_anomaly(c,s,i))return true;
    return false;
}
bool inflict(C c,int s,int status,int chance=100){
    if(c->getPet(1-s).hp<=0)return false;
    return anomaly_triggered(g_core->apply_anomaly_checked(c,1-s,status,random_anomaly_duration(),
                                                            s,chance,ChanceSource::SoulMark));
}
template<class Fn> void watch(C c,int s,EventType e,Fn fn){
    c->event_center_.register_watcher(e,s,c->roundCount,0,false,fn,WatcherScope::ON_STAGE,
        c->watcher_valid_id[s],c->getPet(s).soulMark.id,BattleCallbackCopy::Audited);
}

// 二郎神。封属只清实际被这道封印拦下的槽。两种法天触发各有独立的首次条件。
void giant(C c,int s){
    auto& p=c->getPet(s);
    g_core->reset_hp(c,s,100);
    for(int i=0;i<5;++i)g_core->pp_restore_slot(c,s,c->on_stage[s],i);
    g_core->dispel_active_anomalies(c,s);
    p.on_stage_storage[giantEnd]=c->roundCount+2;
    c->rule_center_.grant_immune(s,int(ImmunityType::ANOMALY),coverage_all(),0,3,c->roundCount,
        2353,true,EffectScope::ON_STAGE,c->on_stage[s],0,2353);
}
bool active(C c,int s){
    return any_int_or(c->getPet(s).on_stage_storage[giantEnd],-1)>=c->roundCount;
}
EffectResult erlangEnter(C c,A a){
    int s=a.owner;
    watch(c,s,EventType::EVENT_OPPONENT_DEFEATED,[s](C b,const BattleEvent& e){
        if(e.actor!=s||e.target!=1-s||b->getPet(s).hp<=0)return;
        auto& mem=b->getPet(s).soulmark_storage;
        if(any_int_or(mem[killSpent]))return;
        mem[killSpent]=1;
        giant(b,s);
    });
    watch(c,s,EventType::EVENT_SKILL_ARMOR_RESOLVED,[s](C b,const BattleEvent& e){
        if(e.actor!=s||e.target!=1-s||e.amount!=2353||!e.blocked)return;
        int slot=b->executing_skill_slot(1-s);
        if(slot>=0&&slot<5)g_core->pp_zero_slot(b,1-s,slot,s);
    });
    return ok;
}
EffectResult erlangStart(C c,A a){
    int s=a.owner,t=1-s;
    bool boosted=false;
    for(int i=0;i<6;++i)boosted|=c->ability_level(s,i)>0;
    if(boosted){
        c->rule_center_.grant_seal(s,a.host_slot,2353,t,SealKind::SEAL_ATTRIBUTE,0,1,false,
                                  EffectScope::ON_STAGE,nullptr,0,false,c->roundCount);
    }else{
        const int extra=c->ws.getTempAbilityValue(t,N::DEFENSE);
        c->ws.battle_attrs[s][N::PHYSICAL_ATTACK]+=extra;
        c->ws.flat_after_level[s][0]+=extra;
    }
    return ok;
}
EffectResult erlangOrder(C c,A a){
    c->ws.must_hit_grant[a.owner]=true;
    if(active(c,a.owner))++c->ws.preemptive_level[a.owner];
    return ok;
}
EffectResult erlangAfter(C c,A a){
    const int s=a.owner;
    auto& p=c->getPet(s);
    if(!used(c,s)||!attack(c,s)||p.hp<=0)return ok;
    const auto& d=c->resolvedDamage;
    int before=p.hp;
    if(d.attackerId==s&&d.isRed&&d.final>0)g_core->heal_amount(c,s,d.final);
    const int limit=any_int_or(p.soulmark_storage[fearThreshold]);
    const bool scared=p.hp-before<=limit&&inflict(c,s,6);
    if(!scared&&limit<300){
        p.soulmark_storage[fearThreshold]=limit+100;
        if(limit+100==300){
            for(int i=0;i<6;++i)g_core->stat_change(c,s,i,1);
            giant(c,s);
        }
    }
    if(active(c,s)&&c->getPet(1-s).hp>0)g_core->drain_hp_amount(c,s,1-s,300);
    return ok;
}

// 鲍尔斯。麻痹结算后重新判断，不能把两个“任意一方”写成 if / else。
EffectResult bowStart(C c,A a){
    int s=a.owner,t=1-s;
    auto& r=row(c,s);
    if(!abnormal(c,s))return ok;
    int i=c->roundChoice[t][1];
    if(c->roundChoice[t][0]==1&&i>=0&&i<5&&c->getPet(t).skills[i].type!=SkillType::Attribute)
        c->ws.dodge_rate[s]=r.at(0)/100.f;
    c->ws.damage_reduce_add[s][0]+=r.at(1);
    return ok;
}
EffectResult bowEnd(C c,A a){
    int s=a.owner;
    if(c->getPet(s).hp<=0)return ok;
    const auto& r=row(c,s);
    if(abnormal(c,s)||abnormal(c,1-s))inflict(c,s,0,r.at(2));
    if(!abnormal(c,s)||!abnormal(c,1-s))
        g_core->heal_amount(c,s,resolve_pet_max_hp(c->getPet(s))*r.at(4)/r.at(3));
    return ok;
}

// 蒙鲁特。固有霜棘是整场一次，随机霜棘只认上一轮结算的唯一最高槽。
bool thorn(C c,int s,int slot){
    auto& p=c->getPet(s);
    auto& mem=p.on_stage_storage;
    return slot>=0&&slot<5&&((slot==0&&!any_int_or(p.soulmark_storage[thornLost]))||
        (any_int_or(mem[thornRound],-1)==c->roundCount&&any_int_or(mem[thornSlot],-1)==slot));
}
EffectResult rescue(C c,const EffectArgs& a){
    int s=a.int_args[0];
    auto& p=c->getPet(s);
    if(c->on_stage[s]!=a.int_args[1]||p.soulMark.id!=2230||p.hp>0||
       any_int_or(p.soulmark_storage[thornLost]))return ok;
    p.soulmark_storage[thornLost]=1;
    p.hp=1;
    g_core->dispel_active_anomalies(c,s);
    return ok;
}
EffectResult frostEnter(C c,A a){
    int s=a.owner;
    watch(c,s,EventType::EVENT_SKILL_USED,[s](C b,const BattleEvent& e){
        if(e.actor!=1-s||any_int_or(b->getPet(s).soulmark_storage[thornLost]))return;
        State st=b->is_second_mover(e.actor)?State::BATTLE_SECOND_AFTER_ACTION_END:
                                             State::BATTLE_FIRST_AFTER_ACTION_END;
        Effect fx(2230,0,e.actor,0,EffectArgs(std::vector<int>{s,b->on_stage[s]}),rescue);
        auto node=std::make_unique<ContinuousEffect>(fx,st,e.actor,1,b->roundCount);
        node->once_=true;
        node->source_id_=2230;
        b->register_soulmark_effect(st,e.actor,std::move(node));
    });
    return ok;
}
EffectResult frostOrder(C c,A a){
    int s=a.owner;
    auto& mem=c->getPet(s).on_stage_storage;
    if(any_int_or(mem[thornRound],-1)==c->roundCount&&any_int_or(mem[thornSlot],-1)<0)
        c->ws.damage_reduce_add[s][0]+=25;
    if(c->roundChoice[s][0]!=1||!thorn(c,s,c->executing_skill_slot(s)))return ok;
    ++c->ws.preemptive_level[s];
    c->ws.must_hit_grant[s]=true;
    c->rule_center_.grant_penetrate(s,RuleCategory::PENETRATE_ATTACK,s,1,true,true,0,1,
                                   c->roundCount,EffectScope::ON_STAGE,2230,0);
    return ok;
}
EffectResult frostAfter(C c,A a){
    int s=a.owner;
    if(used(c,s)&&thorn(c,s,c->executing_skill_slot(s))&&!inflict(c,s,5))inflict(c,s,28);
    return ok;
}
EffectResult frostEnd(C c,A a){
    int s=a.owner;
    auto& p=c->getPet(s);
    if(p.hp<=0)return ok;
    int high=0,slot=-1;
    for(int i=0;i<5;++i){
        auto& skill=p.skills[i];
        if(skill.id<=0||skill.maxPP<=0)continue;
        skill.pp=choose_soul_range(*c,2230,i,s,s,1,5);
        if(skill.pp>high){high=skill.pp;slot=i;}
        else if(skill.pp==high)slot=-1;
    }
    p.on_stage_storage[thornRound]=c->roundCount+1;
    p.on_stage_storage[thornSlot]=slot;
    return ok;
}

// 神谕波塞冬。体力比较锁定回合开始时。先制奖励在真的用招后消费，空过保留。
EffectResult seaEnter(C c,A a){
    int s=a.owner;
    watch(c,s,EventType::EVENT_TAKE_DAMAGE,[s](C b,const BattleEvent& e){
        if(e.target!=s||e.actor!=1-s||e.damage_kind!=int(DamageKind::NORMAL))return;
        const auto& r=row(b,s);
        if(e.amount>r.at(0))inflict(b,s,15,r.at(1));
    });
    return ok;
}
EffectResult seaStart(C c,A a){
    int s=a.owner;
    auto& p=c->getPet(s);
    int hp=c->getPet(1-s).hp;
    const auto& r=row(c,s);
    if(p.hp>hp){
        c->ws.damage_add_pct[s]+=r.at(4);
        p.on_stage_storage[seaHigh]=c->roundCount;
    }else if(p.hp<hp){
        c->ws.damage_reduce_add[s][0]+=r.at(5);
        p.on_stage_storage[seaLow]=c->roundCount;
    }
    return ok;
}
EffectResult seaOrder(C c,A a){
    int s=a.owner;
    if(any_int_or(c->getPet(s).on_stage_storage[seaPriority]))c->ws.preemptive_level[s]+=row(c,s).at(3);
    return ok;
}
EffectResult seaHit(C c,A a){
    int s=a.owner;
    if(any_int_or(c->getPet(s).on_stage_storage[seaHigh],-1)==c->roundCount&&attack(c,s))
        c->ws.boost_pierced[1-s]=true;
    return ok;
}
EffectResult seaAfter(C c,A a){
    int s=a.owner;
    if(!used(c,s))return ok;
    auto& mem=c->getPet(s).on_stage_storage;
    const auto& d=c->resolvedDamage;
    const auto& r=row(c,s);
    mem[seaPriority]=int(attack(c,s)&&d.attackerId==s&&d.isRed&&d.final>r.at(2));
    if(any_int_or(mem[seaLow],-1)==c->roundCount&&c->getPet(1-s).hp>0)g_core->drain_hp(c,s,1-s,r.at(6));
    return ok;
}
}
#define ST174(phase,fn) SOUL_NODE(State::phase,&pets_a::on_stage<fn>,false,false,SoulScope::STAGE,true)
SOUL_PROGRAM(2353,{
    ST174(OPERATION_ENTER_EXIT_STAGE,erlangEnter),ST174(BATTLE_ROUND_START,erlangStart),
    ST174(BATTLE_FIRST_MOVE_RIGHT,erlangOrder),ST174(BATTLE_FIRST_AFTER_ACTION,erlangAfter),
    ST174(BATTLE_SECOND_AFTER_ACTION,erlangAfter)
})
SOUL_PROGRAM(2301,{
    ST174(BATTLE_ROUND_START,bowStart),ST174(BATTLE_ROUND_END,bowEnd)
})
SOUL_PROGRAM(2230,{
    ST174(OPERATION_ENTER_EXIT_STAGE,frostEnter),ST174(BATTLE_FIRST_MOVE_RIGHT,frostOrder),
    ST174(BATTLE_FIRST_AFTER_ACTION,frostAfter),ST174(BATTLE_SECOND_AFTER_ACTION,frostAfter),
    ST174(BATTLE_OLD_ROUND_END_2,frostEnd)
})
SOUL_PROGRAM(2066,{
    ST174(OPERATION_ENTER_EXIT_STAGE,seaEnter),ST174(BATTLE_ROUND_START,seaStart),
    ST174(BATTLE_FIRST_MOVE_RIGHT,seaOrder),ST174(BATTLE_FIRST_SKILL_EFFECT,seaHit),
    ST174(BATTLE_SECOND_SKILL_EFFECT,seaHit),ST174(BATTLE_FIRST_AFTER_ACTION,seaAfter),
    ST174(BATTLE_SECOND_AFTER_ACTION,seaAfter)
})
#undef ST174
