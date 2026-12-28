 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
EffectResult arm_reflect_watcher(BattleContext* ctx, int self, int rounds, int value,
                                 bool by_percent) {
     
    const bool bound = by_percent;   
    const int epoch = ctx->round_effect_valid_id[self];
     
     
    const int start = bound
        ? register_round_effect(ctx, State::BATTLE_ROUND_END, self, 580, rounds, {self, 1-self},
                                [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; })
        : ctx->roundCount;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, start, rounds,  false,
        [self, value, by_percent, bound, epoch, start](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (bound && (c->roundCount < start || c->round_effect_valid_id[self] != epoch)) {
                return;
            }
             
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;
            }
            const int actor = ev.actor;
            if (actor < 0 || actor > 1) {
                return;
            }
            const int back = by_percent ? ev.amount * value / 100 : value;
            if (back > 0) {
                (void)g_core->deal_pink_damage(c, actor, back, DamageKind::FIXED, self);
            }
        },
        bound ? WatcherScope::ON_STAGE : WatcherScope::TEAM,
        bound ? ctx->watcher_valid_id[self] : 0, bound ? 580 : 0);
    return EffectResult::kOk;
}

EffectResult effect_462_reflect_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int fixed = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || fixed <= 0) {
        return EffectResult::kOk;
    }
    return arm_reflect_watcher(ctx, self, rounds, fixed,  false);
}

EffectResult effect_580_reflect_pct(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    return arm_reflect_watcher(ctx, self, rounds, pct,  true);
}

}   

SKILL_EFFECT(462, effect_462_reflect_fixed)
SKILL_EFFECT(580, effect_580_reflect_pct)
