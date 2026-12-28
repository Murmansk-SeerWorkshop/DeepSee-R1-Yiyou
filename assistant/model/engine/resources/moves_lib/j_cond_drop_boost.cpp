 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult effect_414_cond_double_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 414, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 414, args,
                     "布局=[owner,target,slot,delta,anomaly]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int slot = args.int_args[2];
    const int delta = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 414, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 414, args,
                     "槽位越界");
    EFFECT_ARG_GUARD(delta < 0, 414, args, "需要 delta<0（弱化字面）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 414, args, "异常码越界");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int amount = -delta * (g_core->has_active_anomaly(ctx, opp, anomaly) ? 2 : 1);
    (void)g_core->stat_drop(ctx, opp, slot, amount, self);
    return EffectResult::kOk;
}

 
EffectResult effect_175_anomaly_self_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 175, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 175, args,
                     "布局=[owner,target,slot,chance,amount]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int slot = args.int_args[2];
    const int chance = args.int_args[3];
    const int amount = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 175, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 175, args,
                     "槽位越界");
    EFFECT_ARG_GUARD(chance > 0 && amount > 0, 175, args, "需要 chance>0 && amount>0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    if (!ctx->has_any_active_abnormal_status(opp)) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 175, 0, self, self, chance)) {
        (void)g_core->stat_change(ctx, self, slot, amount);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_690_boost_lost_seal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 690, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 690, args,
                     "布局=[owner,target,rounds]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 690, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 690, args, "需要 rounds>0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::NextRounds);
    const int expire = start + rounds;
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, start, rounds,  false,
        [self, start, expire](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->seal_skill) {
                return;
            }
             
            if (ev.target != self || ev.stat_loss_kind < 0) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
             
            const int seal_rounds = expire - c->roundCount;
            c->rule_center_.grant_seal(self, -1, 690, 1 - self, SealKind::SEAL_ATTRIBUTE,
                                         0, seal_rounds, true, EffectScope::ON_STAGE, nullptr,
                                         c->round_effect_valid_id[self], false, c->roundCount);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(414, effect_414_cond_double_drop)
SKILL_EFFECT(175, effect_175_anomaly_self_boost)
SKILL_EFFECT(690, effect_690_boost_lost_seal_window)
