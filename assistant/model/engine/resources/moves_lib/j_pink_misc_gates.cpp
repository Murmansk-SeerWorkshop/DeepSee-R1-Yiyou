 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
void j168_arm_rider(BattleContext* ctx, int owner, int rounds_left, int pct);

EffectResult j168_rearm_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds_left = args.int_args[1];
    const int pct = args.int_args[2];
    const int effect_id = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds_left < 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    j168_arm_rider(ctx, owner, rounds_left, pct);
    (void)effect_id;
    return EffectResult::kOk;
}

void j168_arm_rider(BattleContext* ctx, int owner, int rounds_left, int pct) {
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  1,
         false,
        [owner, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            const int pink = c->getPet(owner).hp * pct / 100;
            if (pink > 0) {
                (void)g_core->deal_pink_damage(c, 1 - owner, pink, DamageKind::PERCENT_VALUE,
                                               owner);
            }
        },
        WatcherScope::TEAM);
     
    if (rounds_left > 0) {
        (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 992,
                                           1,
                                          std::vector<int>{owner, rounds_left - 1, pct, 992},
                                          &j168_rearm_tick);
    }
}

 
 
EffectResult effect_992_attack_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 992, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 992, args,
                     "992 布局=[owner,target,回合,pct]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 992, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 992, args, "需要 回合/pct > 0");
    j168_arm_rider(ctx, owner, rounds - 1, pct);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1461_heal_equal_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1461, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1461, args,
                     "1461 布局=[owner,target,denom]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1461, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1461, args, "需要 denom > 0");
    if (!g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int hp_before = ctx->getPet(owner).hp;
    const int healed = heal_max_hp_fraction(ctx, owner, denom);    
    if (hp_before < ctx->getPet(opp).hp && healed > 0) {
         
        (void)g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1205_second_all_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1205, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1205, args,
                     "1205 布局=[owner,target,delta]");
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && delta > 0, 1205, args,
                     "需要 owner∈{0,1} delta>0");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    all_stats_up(ctx, owner, delta);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(992, effect_992_attack_pink_window)
SKILL_EFFECT(1461, effect_1461_heal_equal_pink)
SKILL_EFFECT(1205, effect_1205_second_all_up)
