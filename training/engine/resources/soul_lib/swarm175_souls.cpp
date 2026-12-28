// effect_icon 1081、1769、1581、1257。对战私有条件仅随各自精灵保存。
// 魔盾的物特取 effect_des 85、86；控场判定取 319。参见 test/scenario/21400。
#include "pets_a_stage.h"
#include <effects/spirit_lifecycle.h>
#include "fix51e_shield.h"
#include "../moves_lib/add09_carrier.h"
#include "../absorb.h"

namespace {
using C = BattleContext;
using A = const SoulNodeArgs&;
using R = EffectResult;
constexpr R ok = R::kOk;
constexpr int firstVisit = 1750001, lotusStatus = 1750002;
constexpr int shadowUntil = 1750003, netherUntil = 1750004;
constexpr int bladeBoost = 1750005, nextCrit = 1750006, bladeFast = 1750007;
constexpr int evade = 1750008, demonFast = 1750009, healthAtCast = 1750010;

const auto& row(C* c,int s) { return c->getPet(s).soulMark.args.owned_int_args; }
int value(const ElfPet& p,int key) {
    auto it=p.on_stage_storage.find(key);
    return it==p.on_stage_storage.end() ? -1 : any_int_or(it->second,-1);
}
const Skills* chosen(C* c,int s) {
    int slot=c->executing_skill_slot(s);
    if (c->roundChoice[s][0]!=1 || slot<0) return nullptr;
    return &c->getPet(s).skills[slot];
}
template<class F> void watch(C* c,int s,EventType event,F fn) {
    c->event_center_.register_watcher(event,s,c->roundCount,0,false,fn,WatcherScope::ON_STAGE,
        c->watcher_valid_id[s],c->getPet(s).soulMark.id,BattleCallbackCopy::Audited);
}
bool control(C* c,int s,int id,int chance) {
    return anomaly_triggered(g_core->apply_anomaly_checked(c,1-s,id,random_anomaly_duration(),
        s,chance,ChanceSource::SoulMark));
}
void immune(C* c,int s,AbnormalStatusId id) {
    int mark=c->getPet(s).soulMark.id;
    c->grant_immunity(s,ImmunityType::ANOMALY,coverage_all(),1ULL<<int(id),
        0,mark,true,EffectScope::ON_STAGE,0,mark,ImmunityTier::Ancient);
}
bool block(C* c,int s) {
    auto& d=c->resolvedDamage;
    if (d.defenderId!=s || !d.isRed || d.final<=0 || d.skip_routine_block ||
        c->ws.attack_credential[1-s].ignore_attack_immunity) return false;
    return !damage_guard_suppressed(c,s);
}
void cancel(C* c,int s,int amount) {
    try_block_current_red_damage(c,s);
    BattleEvent ev{EventType::EVENT_DAMAGE_IMMUNED,1-s,s,amount};
    ev.damage_kind=int(DamageKind::NORMAL);
    c->event_center_.emit(ev);
}

// 葬生魔莲。以首次登场为起点，换下再上也不重置。
R lotusEnter(C* c,A a) {
    int s=a.owner;
    c->getPet(s).soulmark_storage.try_emplace(firstVisit,c->roundCount+int(c->currentState==State::CHOOSE_AFTER_DEATH));
    DeathInterceptor hook;
    hook.owner=s;
    hook.source_effect_id=1385;
    hook.sees_hp_consume=false;
    hook.fn=[s](C* b,int side,int slot,int,DefeatCause){
        if (side!=s || b->on_stage[s]!=slot) return false;
        auto& p=b->getPet(s);
        if (p.soulMark.id!=1385 || !p.soulmark_storage.count(firstVisit)) return false;
        const auto& r=row(b,s);
        int elapsed=std::max(0,b->roundCount-any_int_or(p.soulmark_storage.at(firstVisit)));
        int chance=r.at(0)-elapsed*r.at(2);
        if (chance<=0 || !roll_soul_percent(*b,1385,0,s,s,chance)) return false;
        p.hp=r.at(1);
        return true;
    };
    g_core->register_death_interceptor(c,hook);
    return ok;
}
R lotusStart(C* c,A a) {
    c->getPet(a.owner).on_stage_storage[lotusStatus]=int(c->has_any_active_abnormal_status(a.opp));
    return ok;
}
R lotusBefore(C* c,A a) {
    int s=a.owner;
    auto k=chosen(c,s);
    if (!k) return ok;
    const auto& r=row(c,s);
    if (value(c->getPet(s),lotusStatus)==0)
        control(c,s,int(AbnormalStatusId::Fear),r.at(5));
    else if (k->type!=SkillType::Attribute) {
        int amount=resolve_pet_max_hp(c->getPet(1-s))/r.at(3);
        g_core->deal_pink_damage(c,1-s,amount,DamageKind::PERCENT_VALUE,s);
        g_core->heal_amount(c,s,amount);
    }
    return ok;
}

// 该洛西斯。命名魔盾不计入数值盾；同类重开刷新。只在对应攻击出手前给闪避。
int compareShield(C* c,int s) {
    return c->getPet(s).shield_bank_.total()-c->getPet(1-s).shield_bank_.total();
}
R earthEnter(C* c,A a) {
    int s=a.owner;
    immune(c,s,AbnormalStatusId::Petrify);
    soul_shield::expire_on_leave(c,s,2160);
    c->register_damage_effect(DamagePhase::AMP,s,DamageEffectCategory::AMP,
        [](C* b,int owner){
            auto& d=b->resolvedDamage;
            if (d.attackerId==owner && d.isRed && compareShield(b,owner)>0) {
                int n=row(b,owner).at(0);
                d.addPct+=n;
                d.final=d.final*(100+n)/100;
            }
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    c->register_damage_effect(DamagePhase::REDUCE_PCT,s,DamageEffectCategory::MITIGATE,
        [](C* b,int owner){
            auto& d=b->resolvedDamage;
            if (d.defenderId==owner && d.isRed && compareShield(b,owner)<0)
                d.reduce_general(row(b,owner).at(1));
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    c->register_pink_damage_effect(PinkDamagePhase::REDUCE_EXTRA,s,[](C* b,int owner){
        auto& d=b->resolvedPink;
        if (d.target==owner && compareShield(b,owner)<0)
            d.final=d.final*(100-row(b,owner).at(1))/100;
    },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    return ok;
}
R earthAfter(C* c,A a) {
    int s=a.owner;
    auto& p=c->getPet(s);
    if (p.hp<=0 || c->skill_use_seq[s]==c->ws.skill_use_seq_round_start[s]) return ok;
    bool attribute=c->ws.skill_type_view[s]==int(SkillType::Attribute);
    const auto& r=row(c,s);
    int n=r.at(attribute?5:4);
    p.on_stage_storage[attribute?netherUntil:shadowUntil]=c->round_effect_start_round(s,n)+n;
    if (value(p,shadowUntil)>c->roundCount && value(p,netherUntil)>c->roundCount)
        control(c,s,int(AbnormalStatusId::Fatigue),r.at(6));
    return ok;
}
R earthEnd(C* c,A a) {
    int s=a.owner;
    auto& p=c->getPet(s);
    int h=c->getPet(1-s).hp;
    if (p.hp<=0 || h<=0) return ok;
    if (p.hp>h) {
        int n=resolve_pet_max_hp(p)/row(c,s).at(2);
        p.shield_bank_.add(ShieldBank::kSoulShieldPriority,n,2160,0);
    } else if (p.hp<h) {
        int before=p.hp;
        g_core->heal_amount(c,s,resolve_pet_max_hp(p)/row(c,s).at(3));
        if (p.hp>before) g_core->deal_pink_damage(c,1-s,p.hp-before,DamageKind::PERCENT_VALUE,s);
    }
    return ok;
}

// 命中判定在攻击方的桶中执行。挂一轮对侧节点，读取动作当时的魔盾和必暴次数。
R foeBefore(C* c,const EffectArgs& a) {
    int s=a.int_args[0],t=1-s;
    const auto& p=c->getPet(s);
    const auto* k=chosen(c,t);
    if (!k || k->type==SkillType::Attribute || p.hp<=0 || c->on_stage[s]!=a.int_args[1]) return ok;
    if (p.soulMark.id==2160) {
        if (value(p,k->type==SkillType::Physical?shadowUntil:netherUntil)>c->roundCount)
            c->ws.dodge_rate[s]=1.0f;
    } else if (p.soulMark.id==1936 && value(p,nextCrit)==c->watcher_valid_id[t]) {
        c->ws.must_crit[t]=true;
    }
    return ok;
}
R arm(C* c,A a) {
    int s=a.owner,t=1-s;
    auto& p=c->getPet(s);
    if (p.soulMark.id==1936) {
        bool up=std::ranges::any_of(c->ability_levels[s],[](int level){return level>0;});
        p.on_stage_storage[bladeBoost]=int(up);
    }
    for (State st:{State::BATTLE_FIRST_BEFORE_SKILL_HIT,State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        int id=p.soulMark.id;
        Effect e(id,0,t,0,EffectArgs(std::vector<int>{s,c->on_stage[s]}),foeBefore);
        auto node=std::make_unique<ContinuousEffect>(e,st,t,1,c->roundCount);
        node->source_id_=id;
        node->once_=true;
        c->register_soulmark_effect(st,t,std::move(node));
    }
    return ok;
}

// 兰斯洛特伙伴。反击分为百分比反弹、独立真伤、等量恢复三段。
R bladeEnter(C* c,A a) {
    int s=a.owner;
    c->register_damage_effect(DamagePhase::BLOCK,s,DamageEffectCategory::BLOCK,
        [](C* b,int owner){
            auto& d=b->resolvedDamage;
            if (!d.isCrit || !block(b,owner)) return;
            const auto& r=row(b,owner);
            int amount=d.final;
            cancel(b,owner,amount);
            g_core->deal_pink_damage(b,1-owner,amount,DamageKind::PERCENT_VALUE,owner);
            g_core->deal_true_damage(b,1-owner,r.at(0),owner);
            g_core->heal_amount(b,owner,r.at(0));
            b->getPet(owner).on_stage_storage[bladeFast]=b->roundCount+1;
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    watch(c,s,EventType::EVENT_STAT_BOOSTS_LOST,[s](C* b,const BattleEvent& e){
        if (e.target!=s || (e.stat_loss_kind!=0 && e.stat_loss_kind!=1)) return;
        const auto& r=row(b,s);
        if (control(b,s,r.at(3),r.at(2))) return;
        g_core->break_round_effects(b,1-s);
        // 这一次仅限原来的双方，任意一方换下就失效。
        if (r.at(4)==1) b->getPet(s).on_stage_storage[nextCrit]=b->watcher_valid_id[1-s];
    });
    watch(c,s,EventType::EVENT_SKILL_USED,[s](C* b,const BattleEvent& e){
        if (e.used_attribute) return;
        if (e.actor==1-s) b->getPet(s).on_stage_storage.erase(nextCrit);
        if (e.actor==s && value(b->getPet(s),bladeBoost)==1)
            absorb_hp::take(b,s,1-s,resolve_pet_max_hp(b->getPet(1-s))/row(b,s).at(5),DamageKind::PERCENT_VALUE);
    });
    return ok;
}

// 无上·万魔天尊。暴击且携带 2190[12] 的必免零反弹由既有携带效果处理。
R demonEnter(C* c,A a) {
    int s=a.owner;
    immune(c,s,AbnormalStatusId::Fear);
    bool enhanced=false;
    for (const auto& k:c->getPet(s).skills)
        for (const auto& fx:k.rawEffectRecords)
            if (fx.effect_id==2190 && fx.args.size()==1 && fx.args[0]==12) enhanced=true;
    c->register_damage_effect(DamagePhase::BLOCK,s,DamageEffectCategory::BLOCK,
        [enhanced](C* b,int owner){
            const auto& d=b->resolvedDamage;
            if (!block(b,owner) || (d.isCrit && enhanced)) return;
            const auto& r=row(b,owner);
            if (!roll_soul_percent(*b,1594,0,owner,owner,r.at(0))) {
                b->getPet(owner).on_stage_storage[evade]=b->roundCount+1;
                return;
            }
            int amount=d.final;
            cancel(b,owner,amount);
            if (roll_soul_percent(*b,1594,1,owner,1-owner,r.at(1)))
                g_core->deal_pink_damage(b,1-owner,amount*r.at(2)/100,DamageKind::FIXED,owner);
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    watch(c,s,EventType::EVENT_HIT,[s](C* b,const BattleEvent& e){
        if (e.actor!=s || b->ws.skill_type_view[s]==int(SkillType::Attribute)) return;
        auto& p=b->getPet(s);
        int chance=value(p,healthAtCast);
        if (chance<0 || control(b,s,int(AbnormalStatusId::Fear),chance)) return;
        g_core->heal_amount(b,s,resolve_pet_max_hp(p)/row(b,s).at(4));
        p.on_stage_storage[demonFast]=b->roundCount+1;
    });
    return ok;
}
R demonBefore(C* c,A a) {
    auto& p=c->getPet(a.owner);
    p.on_stage_storage[healthAtCast]=int(100LL*p.hp/resolve_pet_max_hp(p));
    return ok;
}
R priority(C* c,A a) {
    int s=a.owner;
    const auto& p=c->getPet(s);
    const auto& r=row(c,s);
    switch (p.soulMark.id) {
    case 1385:
        if (value(p,lotusStatus)==0) c->ws.preemptive_level[s]+=r.at(4);
        break;
    case 1936:
        if (value(p,bladeFast)==c->roundCount) c->ws.preemptive_level[s]+=r.at(1);
        break;
    case 1594:
        if (value(p,demonFast)==c->roundCount) c->ws.preemptive_level[s]+=r.at(6);
        if (value(p,evade)==c->roundCount) c->ws.dodge_rate[s]=r.at(3)/100.f;
        break;
    }
    return ok;
}
#define S175(st,fn) SOUL_NODE(State::st,&pets_a::on_stage<fn>,false,false,SoulScope::STAGE,true)
SOUL_PROGRAM(1385,{
    S175(OPERATION_ENTER_EXIT_STAGE,lotusEnter),S175(BATTLE_ROUND_START,lotusStart),
    S175(BATTLE_FIRST_MOVE_RIGHT,priority),S175(BATTLE_FIRST_BEFORE_SKILL_HIT,lotusBefore),
    S175(BATTLE_SECOND_BEFORE_SKILL_HIT,lotusBefore)})
SOUL_PROGRAM(2160,{
    S175(OPERATION_ENTER_EXIT_STAGE,earthEnter),S175(BATTLE_ROUND_START,arm),
    S175(BATTLE_FIRST_AFTER_ACTION,earthAfter),S175(BATTLE_SECOND_AFTER_ACTION,earthAfter),
    S175(BATTLE_ROUND_END,earthEnd)})
SOUL_PROGRAM(1936,{
    S175(OPERATION_ENTER_EXIT_STAGE,bladeEnter),S175(BATTLE_ROUND_START,arm),
    S175(BATTLE_FIRST_MOVE_RIGHT,priority)})
SOUL_PROGRAM(1594,{
    S175(OPERATION_ENTER_EXIT_STAGE,demonEnter),S175(BATTLE_FIRST_BEFORE_SKILL_HIT,demonBefore),
    S175(BATTLE_SECOND_BEFORE_SKILL_HIT,demonBefore),S175(BATTLE_FIRST_MOVE_RIGHT,priority)})
#undef S175
}
