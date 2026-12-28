// effect_icon 1859、2120、1761（暗之女神伙伴）、2018。仅登记战斗规则，不公开计数。
#include "pets_a_stage.h"
#include "../add05_rules.h"
#include "../moves_lib/add09_carrier.h"
namespace {
using C=BattleContext*;
using N=const SoulNodeArgs&;
constexpr auto ok=EffectResult::kOk;
constexpr int peace=1730010, peaceClock=1730040, peaceGuard=1730041;
constexpr int sleepTax=1730050,dead=1730051,sick=1730052,priority=1730053,flame=1730054;
bool afflicted(C c,int s){
    for(int i=0;i<kOfficialAbnormalStatusSlotCount;i++)
        if(g_core->has_active_anomaly(c,s,i))return true;
    return false;
}
void stack(ShieldBank& bank,int id,int n){
    if(n<=0)return;
    int old=bank.quantity_of(id);
    if(old>0)bank.refresh_source(id,old+n);
    else bank.add(ShieldBank::kSoulShieldPriority,n,id,0);
}
bool carries(const Skills& m,int id){
    return std::ranges::any_of(m.rawEffectRecords,[id](const auto& r){return r.effect_id==id;});
}
#define AT(st,fn) SOUL_NODE(State::st,&pets_a::on_stage<fn>,false,false,SoulScope::STAGE,true)
#define AFTER(fn) AT(BATTLE_FIRST_AFTER_ACTION,fn),AT(BATTLE_SECOND_AFTER_ACTION,fn)

// 卓尔布。2190 的日轮/月轮已在 pets_a.cpp 自行接管，此处不重复掷。
EffectResult bladeEnter(C c,N a){
    int s=a.owner,t=1-s;
    auto& p=c->getPet(s);auto& q=c->getPet(t);
    stack(p.shield_bank_,2254,q.shield_bank_.total());
    stack(p.hood_bank_,2254,q.hood_bank_.total());
    q.shield_bank_.clear();q.hood_bank_.clear();
    for(auto& m:p.skills)if(carries(m,2190))return ok;
    c->event_center_.register_watcher(EventType::EVENT_SKILL_USED,s,c->roundCount,0,false,
        [s,t](C b,const BattleEvent& e){
            if(e.used_attribute||e.actor<0||e.actor>1)return;
            const auto& user=b->getPet(e.actor);
            const auto& me=b->getPet(s);
            const bool fire=e.actor==s;
            if((fire?me.shield_bank_:me.hood_bank_).empty())return;
            if(!b->ws.must_hit_grant[e.actor]&&!std::ranges::any_of(user.skills,[&](const Skills& m){
                return m.id==e.skill_id&&m.must_hit;
            }))return;
            const auto& v=me.soulMark.args.owned_int_args;
            bool improved=std::ranges::any_of(me.skills,[](const auto& m){return carries(m,2424);});
            int i=fire?3:0;
            if(!roll_soul_percent(*b,2254,fire?1:0,s,t,std::min(100,v.at(i)+(improved?50:0))))return;
            g_core->apply_anomaly_checked(b,t,fire?22:15,random_anomaly_duration(),s,v.at(i+1),ChanceSource::SoulMark);
            if(fire)b->ws.damage_add_pct[s]+=v.at(i+2);
            else b->ws.damage_reduce_add[s][0]+=v.at(i+2);
        },WatcherScope::ON_STAGE,c->watcher_valid_id[s],2254,BattleCallbackCopy::Audited);
    return ok;
}
EffectResult bladeAfter(C c,N a){
    int s=a.owner,t=1-s;
    if(!add05::used(c,s)||!add05::attack(c,s)||!afflicted(c,t))return ok;
    auto& p=c->getPet(s);
    int n=g_core->consume_shield(c,s,p.shield_bank_.total(),nullptr);
    int broken=0;
    n+=p.hood_bank_.consume(p.hood_bank_.total(),&broken);
    for(int i=0;i<broken;++i)c->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN,-1,s});
    if(n>0)g_core->deal_pink_damage(c,t,n,DamageKind::FIXED,s);
    return ok;
}
SOUL_PROGRAM(2254,{AT(OPERATION_ENTER_EXIT_STAGE,bladeEnter),AFTER(bladeAfter)})

// 米罗博士。复活没有独立事件，记录阵亡槽并在后续阶段、再次登场前比较两边阵容。
// 消逝、换人、空位都不计复活。
void observe(C c,ElfPet& doctor){
    int mask=0,was=any_int_or(doctor.soulmark_storage[dead]);
    for(int side:{0,1})for(int i=0;i<6;i++){
        const auto& q=c->seerRobot[side].elfPets[i];
        if(q.id<=0||c->is_vanished(side,i))continue;
        int bit=1<<(6*side+i);
        if(q.hp<=0)mask|=bit;
        else if(was&bit)doctor.soulmark_storage[sleepTax]=0;
    }
    doctor.soulmark_storage[dead]=mask;
}
EffectResult history(C c,N a){
    auto& p=c->seerRobot[a.owner].elfPets[a.host_slot];
    observe(c,p);
    if(!p.soulmark_storage.emplace(1730055,true).second)return ok;
    c->event_center_.register_watcher(EventType::EVENT_DEATH,a.owner,c->roundCount,0,false,
        [s=a.owner,i=a.host_slot](C b,const BattleEvent& e){
            if(e.target<0||e.target>1||e.slot<0||e.slot>=6)return;
            auto& q=b->seerRobot[s].elfPets[i];
            q.soulmark_storage[dead]=any_int_or(q.soulmark_storage[dead])|(1<<(6*e.target+e.slot));
        },WatcherScope::TEAM,0,2531,BattleCallbackCopy::Audited);
    return ok;
}
EffectResult physicianEnter(C c,N a){
    int s=a.owner,t=1-s;
    auto& p=c->getPet(s);observe(c,p);
    if(g_core->clear_stat_boosts_as(c,t,s)<=0)return ok;
    int n=any_int_or(p.soulmark_storage[sleepTax]);
    auto result=g_core->apply_anomaly_checked(c,t,8,3-n,s,100,ChanceSource::SoulMark);
    if(!anomaly_triggered(result))return ok;
    p.soulmark_storage[sleepTax]=std::min(2,n+1);
    // 阵亡补位发生在旧轮自然扣减之后。保留异常上限裁出的实际睡眠时长，
    // 只把仍以旧轮起算的到期轮顺延一次，首发和主动切换不顺延。
    if(c->currentState==State::CHOOSE_AFTER_DEATH){
        const int cap=c->anomaly_duration_cap[t];
        const int span=cap>0?std::min(3-n,cap):3-n;
        const int end=c->abnormal_status_end_round[t][8];
        if(end==c->roundCount+span)
            g_core->set_abnormal_status_end_round(c,t,8,end+1);
    }
    return ok;
}
EffectResult physicianStart(C c,N a){
    int s=a.owner;
    auto& v=c->getPet(s).on_stage_storage;
    if(any_int_or(v[priority],-1)==c->roundCount)++c->ws.preemptive_level[s];
    v[sick]=afflicted(c,s)?c->roundCount:-1;
    if(any_int_or(v[sick])<0)v[priority]=c->roundCount+1;
    return ok;
}
EffectResult physicianEnd(C c,N a){
    int s=a.owner;
    if(any_int_or(c->getPet(s).on_stage_storage[sick],-1)!=c->roundCount)return ok;
    for(int i=0;i<kOfficialAbnormalStatusSlotCount;i++){
        int end=c->abnormal_status_end_round[s][i];
        if(end>c->roundCount)g_core->set_abnormal_status_end_round(c,s,i,end+2);
    }
    return ok;
}
SOUL_PROGRAM(2531,{
    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE,&history,false,false,SoulScope::ROSTER,true),
    SOUL_NODE(State::BATTLE_OLD_ROUND_END_2,&history,false,false,SoulScope::ROSTER,true),
    AT(OPERATION_ENTER_EXIT_STAGE,physicianEnter),AT(BATTLE_ROUND_START,physicianStart),
    AT(BATTLE_ROUND_END,physicianEnd)})

// 墨纪拉。回合门槛只在轮初采样，先手身份与实际用招分别判断。
EffectResult emberStart(C c,N a){
    int s=a.owner;
    auto& p=c->getPet(s);
    bool active=false;
    for(int i:{0,1})active|=c->has_round_effects(i)||c->rule_center_.has_round_type(i);
    p.on_stage_storage[flame]=active?c->roundCount:-1;
    if(active)c->ws.preemptive_level[s]+=p.soulMark.args.owned_int_args.at(2);
    return ok;
}
EffectResult emberAfter(C c,N a){
    int s=a.owner,t=1-s;
    if(!add05::used(c,s))return ok;
    auto& p=c->getPet(s);const auto& v=p.soulMark.args.owned_int_args;
    if(!c->is_second_mover(s))c->ws.damage_reduce_add[s][0]+=v.at(0);
    if(any_int_or(p.on_stage_storage[flame],-1)!=c->roundCount)return ok;
    auto r=g_core->apply_anomaly_checked(c,t,22,random_anomaly_duration(),s,v.at(3),ChanceSource::SoulMark);
    if(!anomaly_triggered(r)){
        c->rule_center_.grant_immune(t,int(ImmunityType::SKILL_HEAL_BLOCK),coverage_all(),0,v.at(4),
            c->round_effect_start_round(s,v.at(4)),0,true,EffectScope::ON_STAGE,-1,0,2150);
    }
    return ok;
}
EffectResult emberEnd(C c,N a){
    int s=a.owner;
    if(c->preemptive_right!=PreemptiveRight::NONE&&!c->is_second_mover(s)&&c->getPet(s).hp>0&&c->getPet(1-s).hp>0)
        g_core->drain_hp(c,s,1-s,c->getPet(s).soulMark.args.owned_int_args.at(1));
    return ok;
}
SOUL_PROGRAM(2150,{AT(BATTLE_ROUND_START,emberStart),AFTER(emberAfter),
    AT(BATTLE_ROUND_REDUCTION_NEW_ROUND_END,emberEnd)})

// 蜻蜓队长。417 两方共用一个结算点，先同时减数，再判断另一方是否仍然存在。
EffectResult settle(C c,const EffectArgs&){
    int n[2]{};
    for(int s:{0,1}){
        n[s]=any_int_or(c->plugin_storage[peace+s]);
        if(n[s]>0)c->plugin_storage[peace+s]=n[s]-1;
    }
    for(int s:{0,1})if(n[s]==1&&n[1-s]>1){
        for(int i=0;i<6;i++)if(i!=c->on_stage[s]&&c->seerRobot[s].elfPets[i].hp>0)
            g_core->deal_off_field_true_damage(c,s,i,300,1-s,1);
        if(c->getPet(s).hp>0)g_core->deal_true_damage(c,s,300,1-s);
    }
    return ok;
}
void startPeace(C c){
    for(int i:{0,1})c->plugin_storage[peace+i]=4;
    if(!c->plugin_storage.emplace(peaceGuard,true).second)return;
    for(int i:{0,1}){
        c->grant_immunity(i,ImmunityType::ANOMALY,coverage_all(),0,0,peace+i,true,
            EffectScope::TEAM,0,2443,ImmunityTier::Ancient,nullptr,
            [i](C b,int){
                auto& x=b->plugin_storage[peace+i];int n=any_int_or(x);
                if(n<=0)return false;
                x=std::max(1,n-1);return true;
            });
    }
    constexpr auto st=State::BATTLE_OLD_ROUND_END_2;
    Effect fx(peaceClock,0,0,-1,EffectArgs{},settle);
    auto node=std::make_unique<ContinuousEffect>(fx,st,0,-1,c->roundCount);
    node->scope_=EffectScope::TEAM;node->source_id_=2443;
    c->register_soulmark_effect(st,0,std::move(node));
}
bool robot(int id){
    return id==4825||id==4826||id==4827||id==4829||id==4830||id==4831||id==4833;
}
EffectResult captainEnter(C c,N a){
    int s=a.owner;
    startPeace(c);
    c->register_damage_effect(DamagePhase::BLOCK,s,DamageEffectCategory::BLOCK,
        [s](C b,int){
            auto& d=b->resolvedDamage;
            if(!d.isRed||d.defenderId!=s||d.final<=0||d.skip_routine_block||
               !robot(b->getPet(1-s).id)||b->ws.attack_credential[1-s].ignore_attack_immunity)return;
            BattleEvent e{EventType::EVENT_DAMAGE_IMMUNED,1-s,s,d.final};
            e.damage_kind=int(DamageKind::NORMAL);b->event_center_.emit(e);
            d.base=d.afterAdd=d.afterMul=d.final=d.addPct=0;d.mulCoef=0;
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    c->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE,s,c->roundCount,0,false,
        [s](C b,const BattleEvent& e){
            if(e.target!=s||e.damage_kind!=int(DamageKind::TRUE_DMG)||e.amount<=0)return;
            auto& p=b->getPet(s);
            stack(p.shield_bank_,2443,e.amount);stack(p.hood_bank_,2443,e.amount);
            add05::random_two(b,s,2443);
        },WatcherScope::ON_STAGE,c->watcher_valid_id[s],2443,BattleCallbackCopy::Audited);
    return ok;
}
SOUL_PROGRAM(2443,{AT(OPERATION_ENTER_EXIT_STAGE,captainEnter)})
}
