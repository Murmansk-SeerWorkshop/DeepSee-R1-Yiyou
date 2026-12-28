#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>

namespace {

 
EffectResult effect_21_old_reflect_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 21, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 21, args,
                     "需要 [self,opp,回合下限,回合上限,反弹分母]");
    const int self = args.int_args[0];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && lo >= 1 && denom >= 1, 21, args,
                     "需要 回合下限>=1 且 分母>=1");
     
    const int hi_use = hi > lo ? hi : lo;
    const int rounds = hi_use == lo ? lo
        : choose_skill_range(*ctx, 21, 0, self, self, lo, hi_use);
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount, rounds,  false,
        [self, denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->deal_pink_damage) {
                return;
            }
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;
            }
            const int actor = ev.actor;
            if (actor < 0 || actor > 1) {
                return;
            }
            const int back = ev.amount / denom;    
            if (back > 0) {
                (void)g_core->deal_pink_damage(c, actor, back, DamageKind::FIXED, self);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(21, effect_21_old_reflect_shield)
