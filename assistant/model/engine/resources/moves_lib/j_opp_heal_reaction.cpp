 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kTriggerAuditBase = 991071000;    
constexpr int kAppendAuditBase = 991071100;     

 
 
EffectResult effect_1071_opp_heal_reaction(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1071, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1071, args,
                     "1071 布局=[owner,target,外窗回合,内窗回合,固定伤害]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int inner_rounds = args.int_args[3];
    const int fixed = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1071, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && inner_rounds > 0, 1071, args, "窗回合须 > 0");
    EFFECT_ARG_GUARD(fixed >= 0, 1071, args, "固定伤害须 >= 0");
    if (fixed == 0) {
        return EffectResult::kOk;    
    }

    ctx->plugin_storage[kTriggerAuditBase + self] = 0;
    ctx->plugin_storage[kAppendAuditBase + self] = 0;
    ctx->event_center_.register_watcher(
        EventType::EVENT_HEAL_RESTORED, self, ctx->roundCount, rounds,  false,
        [self, opp, inner_rounds, fixed](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != opp) {
                return;    
            }
            const auto it = c->plugin_storage.find(kTriggerAuditBase + self);
            c->plugin_storage[kTriggerAuditBase + self] =
                (it == c->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
            c->event_center_.register_watcher(
                EventType::EVENT_TAKE_DAMAGE, self, c->roundCount, inner_rounds,
                 false,
                [self, opp, fixed](BattleContext* c2, const BattleEvent& e2) {
                    if (!c2 || e2.actor != self || e2.target != opp) {
                        return;
                    }
                    if (e2.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                        return;    
                    }
                    const auto i2 = c2->plugin_storage.find(kAppendAuditBase + self);
                    c2->plugin_storage[kAppendAuditBase + self] =
                        (i2 == c2->plugin_storage.end() ? 0 : any_int_or(i2->second)) + 1;
                    if (g_core && g_core->fixed_damage) {
                        (void)g_core->fixed_damage(c2, opp, fixed);
                    }
                },
                WatcherScope::TEAM);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1071, effect_1071_opp_heal_reaction)
