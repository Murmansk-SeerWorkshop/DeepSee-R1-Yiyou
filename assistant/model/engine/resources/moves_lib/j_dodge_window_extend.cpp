 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kExtendAuditBase = 991832000;    
constexpr int kDamageAuditBase = 991832100;    

 
 
EffectResult j280_1832_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;    
    }
    const int clamped = std::min(pct, 100);
    ctx->ws.hit_rate_mod[opp] *= (1.0f - static_cast<float>(clamped) / 100.0f);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1832_dodge_window_extend(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1832, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1832, args,
                     "1832 布局=[owner,target,回合,闪避%,阈值,延长回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int dodge = args.int_args[3];
    const int threshold = args.int_args[4];
    const int extend = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1832, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1832, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(dodge >= 0 && dodge <= 100, 1832, args, "闪避率须在 [0,100]");
    EFFECT_ARG_GUARD(threshold >= 0, 1832, args, "阈值须 >= 0");
    EFFECT_ARG_GUARD(extend > 0, 1832, args, "延长回合须 > 0");

     
    std::vector<int> tick_args{self, opp, dodge};
    if (dodge > 0) {
        (void)j280_1832_dodge_tick(ctx, EffectArgs(tick_args));
        register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1832, rounds,
                              std::move(tick_args), &j280_1832_dodge_tick);
    }

     
    ctx->plugin_storage[kExtendAuditBase + self] = 0;
    ctx->plugin_storage[kDamageAuditBase + self] = 0;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,  1,  true,
        [self, opp, dodge, threshold, extend](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self || ev.target != opp) {
                return;
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            c->plugin_storage[kDamageAuditBase + self] = ev.amount;
            if (ev.amount <= threshold) {
                return;
            }
            c->plugin_storage[kExtendAuditBase + self] = 1;
            if (dodge <= 0) {
                return;
            }
            std::vector<int> tick_args{self, opp, dodge};
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, self, 1832, extend,
                                        std::move(tick_args), &j280_1832_dodge_tick);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1832, effect_1832_dodge_window_extend)
