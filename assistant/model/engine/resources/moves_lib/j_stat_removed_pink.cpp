 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

constexpr int kTriggerAuditBase = 991474000;    
constexpr int kDamageAuditBase = 991474100;     

 
 
EffectResult effect_1474_stat_removed_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1474, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1474, args,
                     "1474 布局=[owner,target,窗回合,固定伤害]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int fixed = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1474, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1474, args, "窗回合须 > 0");
    EFFECT_ARG_GUARD(fixed >= 0, 1474, args, "固定伤害须 >= 0");

    ctx->plugin_storage[kTriggerAuditBase + self] = 0;
    ctx->plugin_storage[kDamageAuditBase + self] = 0;

    limited_skill::during(ctx, self, 1474, EventType::EVENT_STAT_REMOVED, rounds,
        [self, fixed](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            if (ev.actor < 0 || ev.actor > 1 || ev.actor == self) {
                return;    
            }
            const int count = ev.amount;
            if (count <= 0) {
                return;
            }
            const auto it = c->plugin_storage.find(kTriggerAuditBase + self);
            c->plugin_storage[kTriggerAuditBase + self] =
                (it == c->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
            const int add = count * fixed;
            const auto id = c->plugin_storage.find(kDamageAuditBase + self);
            c->plugin_storage[kDamageAuditBase + self] =
                (id == c->plugin_storage.end() ? 0 : any_int_or(id->second)) + add;
            if (add > 0 && g_core && g_core->fixed_damage) {
                (void)g_core->fixed_damage(c, ev.actor, add);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1474, effect_1474_stat_removed_pink)
