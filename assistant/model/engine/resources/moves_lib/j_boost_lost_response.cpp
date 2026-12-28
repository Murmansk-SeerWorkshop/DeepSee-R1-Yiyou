 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_804_boost_lost_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 804, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 804, args,
                     "804 布局=[owner,target,回合,降幅]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int drop = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     804, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && drop > 0, 804, args, "需要 回合/降幅 > 0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount, rounds,  false,
        [self, opp, drop](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->stat_drop) {
                return;
            }
            for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
                (void)g_core->stat_drop(c, opp, slot, drop, self);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_998_boost_lost_seal_attr(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 998, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 998, args,
                     "998 布局=[owner,target,回合,封属回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     998, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && seal_rounds > 0, 998, args, "需要 回合/封属回合 > 0");
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount, rounds,  false,
        [self, opp, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;
            }
            c->grant_skill_invalid(self, opp,  -1,  998,
                                   SealKind::SEAL_ATTRIBUTE,  0,
                                    seal_rounds,  false,
                                   EffectScope::ON_STAGE);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(804, effect_804_boost_lost_all_down)
SKILL_EFFECT(998, effect_998_boost_lost_seal_attr)
