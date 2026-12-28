 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "counted_damage.h"

#include <memory>

namespace {

 
 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
EffectResult effect_817_vulnerable_mark_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int marked = args.int_args[0];    
    if (marked < 0 || marked > 1) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, 1 - marked, 100);    
    return EffectResult::kOk;
}

 
EffectResult effect_817_onhit_vulnerable_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 817, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 817, args,
                     "需要 [owner,target,rounds]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 817, args, "需要 rounds>0");
     
    limited_skill::during(ctx,self,817,limited_skill::kAttackedEvents,rounds,
        [self](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 817)) {
                return;
            }
             
             
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, self, 817,
                                         1, {ev.actor, self},
                                        &effect_817_vulnerable_mark_tick);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_897_arm_counted_reduce(BattleContext* ctx, int self, int times, int pct) {
    counted_damage::reduce<897>(ctx, self, times, pct);
    return EffectResult::kOk;
}

 
EffectResult effect_897_no_kill_counted_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 897, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 897, args,
                     "需要 [owner,target,times,pct]");
    const int self = args.int_args[0];
    const int times = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && times > 0 && pct > 0, 897, args,
                     "需要 times>0 && pct>0");
     
     
    const std::vector<int> payload{self, 1 - self, times, pct};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(897, 0, self, -1, EffectArgs(payload),
                     [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                         if (!c || !a.int_args || a.int_count < 4) {
                             return EffectResult::kOk;
                         }
                         const int me = a.int_args[0];
                         if (bucket_acting_side(c) != me) {
                             return EffectResult::kOk;    
                         }
                          
                         if (c->getPet(1 - me).hp <= 0) {
                             return EffectResult::kOk;
                         }
                         return effect_897_arm_counted_reduce(c, me, a.int_args[2],
                                                              a.int_args[3]);
                     });
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 897;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
constexpr int k850OnUse = 0;
constexpr int k850RoundStart = 1;

void effect_850_roll_and_grant(BattleContext* ctx, int self, int pct, int subsite) {
    if (!roll_skill_percent(*ctx, 850, subsite, self, self, pct)) {
        return;
    }
    ctx->rule_center_.grant_immune(
        self, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
         1, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  0,
         850);
}

EffectResult effect_850_immune_roll_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    effect_850_roll_and_grant(ctx, self, pct, k850RoundStart);
    return EffectResult::kOk;
}

 
EffectResult effect_850_chance_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 850, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 850, args,
                     "需要 [owner,target,rounds,pct]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && pct > 0, 850, args,
                     "需要 rounds>0 && pct>0");
     
     
    effect_850_roll_and_grant(ctx, self, pct, k850OnUse);
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 850, rounds - 1,
                                    {self, 1 - self, pct}, &effect_850_immune_roll_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_68_lethal_residue_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 68, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 68, args,
                     "需要 [owner,target,rounds]");
    if (!g_core || !g_core->register_death_interceptor) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 68, args, "需要 rounds>0");
     
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    const int slot = ctx->on_stage[self];    
    DeathInterceptor ic;
    ic.source_effect_id = 68;
    ic.owner = self;
    ic.sees_hp_consume = false;    
    ic.fn = [self, slot, start, expire](BattleContext* c, int side, int die_slot, int actor,
                                        DefeatCause cause) -> bool {
        (void)actor;    
        if (!c || side != self || die_slot != slot) {
            return false;
        }
        if (cause != DefeatCause::DAMAGE) {
            return false;    
        }
        if (c->roundCount < start || c->roundCount >= expire) {
            return false;    
        }
        c->seerRobot[side].elfPets[slot].hp = 1;    
        return true;
    };
    g_core->register_death_interceptor(ctx, ic);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(817, effect_817_onhit_vulnerable_window)
SKILL_EFFECT(897, effect_897_no_kill_counted_reduce)
SKILL_EFFECT(850, effect_850_chance_immune_window)
SKILL_EFFECT(68, effect_68_lethal_residue_window)

namespace { constexpr int kCharges897 = counted_damage::key(897); }
STATE_DISPLAY_FN(kCharges897, "未击败减伤剩余次数", counted_damage::display)
