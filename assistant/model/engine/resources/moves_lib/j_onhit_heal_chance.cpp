 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {
constexpr int kPaid=7240001;

 
 
EffectResult effect_724_onhit_chance_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 724, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 724, args,
                     "724 布局=[owner,target,回合,概率,分母]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 724, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0 && denom > 0, 724, args,
                     "需要 回合/概率/分母 > 0");
     

    limited_skill::during(ctx,self,724,EventType::EVENT_TAKE_DAMAGE,rounds,
        [self,chance,denom](BattleContext* b,const BattleEvent& ev){
            if(ev.target!=self || ev.actor!=1-self || ev.damage_kind!=int(DamageKind::NORMAL)
                || ev.amount<=0 || b->getPet(self).hp<=0) return;
            auto& paid=b->getPet(self).on_stage_storage[kPaid];
            if(any_int_or(paid,-1)==b->skill_use_seq[ev.actor]) return;
            paid=b->skill_use_seq[ev.actor];
            if(roll_skill_percent(*b,724,0,self,self,chance))heal_max_hp_fraction(b,self,denom);
        });
    limited_skill::during(ctx,self,724,EventType::EVENT_HIT,rounds,
        [self,chance,denom](BattleContext* c,const BattleEvent& ev){
            if (ev.actor != 1-self || ev.target != self || !executed_skill_is_attack(c,ev.actor)) return;
            const State timing=c->is_second_mover(ev.actor) ? State::BATTLE_SECOND_AFTER_ACTION :
                                                               State::BATTLE_FIRST_AFTER_ACTION;
            Effect heal(724,0,ev.actor,0,EffectArgs(std::vector<int>{self,chance,denom,
                c->watcher_valid_id[self],c->round_effect_valid_id[self]}),
                [](BattleContext* b,const EffectArgs& a){
                    const int side=a.int_args[0];
                    if(any_int_or(b->getPet(side).on_stage_storage[kPaid],-1)!=b->skill_use_seq[1-side] &&
                       b->watcher_valid_id[side]==a.int_args[3] &&
                       b->round_effect_valid_id[side]==a.int_args[4] && b->getPet(side).hp>0 &&
                       roll_skill_percent(*b,724,0,side,side,a.int_args[1]))
                        heal_max_hp_fraction(b,side,a.int_args[2]);
                    return EffectResult::kOk;
                });
            auto once=std::make_unique<ContinuousEffect>(heal,timing,ev.actor,1,c->roundCount);
            once->once_=true;
            c->register_skill_effect(timing,ev.actor,std::move(once));
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(724, effect_724_onhit_chance_heal)
