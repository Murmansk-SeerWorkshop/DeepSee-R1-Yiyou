 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};    

constexpr int kTriggerAuditBase = 991492000;    
constexpr int kHealAuditBase = 991492100;       
constexpr int kStatAuditBase = 991492300;       

 
 
EffectResult effect_492_opp_attr_reaction(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 492, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 492, args,
                     "492 布局=[owner,target,回合,分母,槽1,增量1,槽2,增量2]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int stat1 = args.int_args[4];
    const int delta1 = args.int_args[5];
    const int stat2 = args.int_args[6];
    const int delta2 = args.int_args[7];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     492, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 492, args, "窗回合须 > 0");
    EFFECT_ARG_GUARD(denom > 0, 492, args, "分母须 > 0");
    EFFECT_ARG_GUARD(stat1 >= 0 && stat1 <= 5 && stat2 >= 0 && stat2 <= 5,
                     492, args, "能力码须在 [0,5]");
    if (!g_core || !g_core->heal_amount || !g_core->stat_change) {
        return EffectResult::kOk;
    }

    ctx->plugin_storage[kTriggerAuditBase + self] = 0;
    ctx->plugin_storage[kHealAuditBase + self] = 0;
    ctx->plugin_storage[kStatAuditBase + self * 8 + 0] = 0;
    ctx->plugin_storage[kStatAuditBase + self * 8 + 1] = 0;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, self, ctx->roundCount, rounds,  false,
        [self, opp, denom, stat1, delta1, stat2, delta2](BattleContext* c,
                                                         const BattleEvent& ev) {
            if (!c || ev.actor != opp || !ev.used_attribute) {
                return;    
            }
            const auto it = c->plugin_storage.find(kTriggerAuditBase + self);
            c->plugin_storage[kTriggerAuditBase + self] =
                (it == c->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;

            const int max_hp = max_hp_of(c, self);
            const int want = max_hp / denom;
            int healed = 0;
            if (want > 0
                && g_core->heal_amount(c, self, want) == HealResult::SUCCESS) {
                healed = c->ws.last_heal_amount[self];    
            }
            c->plugin_storage[kHealAuditBase + self] = healed;

            const StatChangeResult r1 =
                g_core->stat_change(c, self, kStatMap[stat1], delta1);
            const StatChangeResult r2 =
                g_core->stat_change(c, self, kStatMap[stat2], delta2);
            c->plugin_storage[kStatAuditBase + self * 8 + 0] = static_cast<int>(r1);
            c->plugin_storage[kStatAuditBase + self * 8 + 1] = static_cast<int>(r2);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(492, effect_492_opp_attr_reaction)
