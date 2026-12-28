 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
int j100_bucket_acting_side(const BattleContext* ctx, int self) {
    if (!ctx) {
        return false;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first == self;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return first != self;
        default:
            return false;
    }
}

constexpr int kDodgeLeft = 9910001;
constexpr int kDodgePct = 9910002;
constexpr int kDodgeApplied = 9910003;

EffectResult j100_991_dodge_tick(BattleContext* c, const EffectArgs& a) {
    const int self=a.int_args[0];
    auto& st=c->plugin_storage;
    if (any_int_or(st[kDodgeLeft+self*10])>0 && selected_skill_is_attack(c,1-self)
        && any_int_or(st[kDodgeApplied+self*10],-1)!=c->roundCount) {
        c->ws.dodge_rate[self]+=any_int_or(st[kDodgePct+self*10])/100.f;
        st[kDodgeApplied+self*10]=c->roundCount;
    }
    return EffectResult::kOk;
}

 
EffectResult j100_991_arm_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int attacks = a.int_args[2];
    const int pct = a.int_args[3];
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!j100_bucket_acting_side(c, self)) {
        return EffectResult::kOk;    
    }
    auto& st=c->plugin_storage;
    st[kDodgeLeft+self*10]=attacks;
    st[kDodgePct+self*10]=pct;
     
    if (st.try_emplace(9910004+self*10,true).second) {
        Effect tick(991,0,self,-1,EffectArgs(std::vector<int>{self}),&j100_991_dodge_tick);
        constexpr auto timing=State::BATTLE_FIRST_MOVE_RIGHT;
        auto next=std::make_unique<ContinuousEffect>(tick,timing,self,-1,c->roundCount);
        next->source_id_=991;
        next->scope_=EffectScope::TEAM;
        c->register_skill_effect(timing,self,std::move(next));
    }
    if (!c->is_second_mover(self)) j100_991_dodge_tick(c,a);
    limited_skill::watch(c,self,991,EventType::EVENT_SKILL_USED,WatcherScope::TEAM,0,
        [self,opp](BattleContext* b,const BattleEvent& e){
            if(e.actor!=opp || e.used_attribute)return false;
            auto& slots=b->plugin_storage;
            int remaining=any_int_or(slots[kDodgeLeft+self*10])-1;
            slots[kDodgeLeft+self*10]=remaining;
            if(any_int_or(slots[kDodgeApplied+self*10],-1)==b->roundCount) {
                b->ws.dodge_rate[self]-=any_int_or(slots[kDodgePct+self*10])/100.f;
                slots.erase(kDodgeApplied+self*10);
            }
            return remaining<=0;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1777_break_noeffect_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1777, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1777, args,
                     "1777 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1777, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0, 1777, args, "需要 概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1777, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->break_round_effects || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::NO_EFFECTS) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_991_dodge_counter(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 991, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 991, args,
                     "991 布局=[owner,target,次数,概率]");
    const int self = args.int_args[0];
    const int fixed_unused = args.int_args[1];
    const int attacks = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && fixed_unused >= 0 && fixed_unused <= 1,
                     991, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(attacks > 0 && pct > 0, 991, args, "需要 次数/概率 > 0");
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(991, 0, self, -1,
                     EffectArgs(std::vector<int>{self, args.int_args[1], attacks, pct}),
                     &j100_991_arm_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 991;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1777, effect_1777_break_noeffect_anomaly)
SKILL_EFFECT(991, effect_991_dodge_counter)
