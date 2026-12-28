 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

 
 
EffectResult effect_642_hit_counter(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 642, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 642, args,
                     "642 布局=[owner,target,rounds,chance,tier]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int tier = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 642, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0, 642, args, "需要 回合/概率 > 0");
     
    int fixed = 0;
    switch (tier) {
        case 0: fixed = 50; break;
        case 2: fixed = 150; break;
        case 3: fixed = 200; break;
        case 4: fixed = 250; break;
        case 5: fixed = 300; break;
        default:
            EFFECT_ARG_GUARD(false, 642, args,
                             "档码 " + std::to_string(tier) + " 不在档位表 {0,2,3,4,5}");
    }
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount, rounds,  false,
        [self, chance, fixed](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->fixed_damage) {
                return;
            }
            if (ev.actor < 0 || ev.actor > 1 || ev.actor == self) {
                return;    
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;    
            }
            if (!roll_skill_percent(*c, 642, 0, self, ev.actor, chance)) {
                return;
            }
            (void)g_core->fixed_damage(c, ev.actor, fixed);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

SKILL_EFFECT(642, effect_642_hit_counter)
