 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult effect_84_onhit_paralysis_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 84, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 84, args,
                     "布局=[owner,target,rounds,pct]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 84, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 84, args, "需要 rounds>0 && pct>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount, rounds,  false,
        [self, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.target != self) {
                return;
            }
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1 || attacker == self) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(c, attacker,
                                                static_cast<int>(AbnormalStatusId::Paralysis),
                                                random_anomaly_duration(), self, pct,
                                                ChanceSource::Skill);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_427_onhit_double_drop_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 427, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 427, args,
                     "布局=[owner,target,rounds,delta]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 427, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 427, args, "需要 rounds>0");
    EFFECT_ARG_GUARD(delta < 0, 427, args, "需要 delta<0（弱化字面；全库实载 -1）");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
     
    auto& mem=ctx->getPet(self).on_stage_storage;
    mem[42701]=ctx->roundCount+rounds;
    mem[42702]=ctx->round_effect_valid_id[self];
    mem[42703]=-delta;
    ctx->rule_center_.grant_carrier(self,427,rounds,ctx->roundCount,EffectScope::ON_STAGE,ctx->round_effect_valid_id[self]);
    if(!mem.emplace(42704,true).second)return EffectResult::kOk;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE,self,ctx->roundCount,0,false,
        [self](BattleContext* c,const BattleEvent& e){
            if(e.actor!=self||e.target!=1-self||e.damage_kind!=int(DamageKind::NORMAL)||e.amount<=0)return;
            auto& data=c->getPet(self).on_stage_storage;
            if(c->roundCount>=any_int_or(data[42701])||c->round_effect_valid_id[self]!=any_int_or(data[42702]))return;
            for(int stat:{2,3})g_core->stat_drop(c,e.target,stat,any_int_or(data[42703]),self);
        },WatcherScope::ON_STAGE,ctx->watcher_valid_id[self],427,BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(84, effect_84_onhit_paralysis_window)
SKILL_EFFECT(427, effect_427_onhit_double_drop_window)
