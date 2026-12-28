 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k623ClearedAuditBase = 996230000;   
constexpr int k623ArmedAuditBase = 996230100;     
constexpr int k493TriggerAuditBase = 994930000;   
constexpr int k493SeenAuditBase = 994930100;      

 
EffectResult must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
 
EffectResult effect_623_clear_drops_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 623, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 623, args,
                     "623 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     623, args, "需要 owner/target ∈ {0,1}");
     
    ctx->plugin_storage[k623ClearedAuditBase + owner] = 0;
    if (rounds <= 0 || !g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int cleared = g_core->clear_stat_drops(ctx, owner);
    ctx->plugin_storage[k623ClearedAuditBase + owner] = cleared;
    if (cleared <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 623, rounds,
                                {owner, target}, &must_crit_tick);
    const auto it = ctx->plugin_storage.find(k623ArmedAuditBase + owner);
    ctx->plugin_storage[k623ArmedAuditBase + owner] =
        (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0)) + 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_493_opp_attack_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 493, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 493, args,
                     "493 布局=[owner,target,窗回合,必暴回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int window_rounds = args.int_args[2];
    const int buff_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 493,
                     args, "需要 owner/target ∈ {0,1}");
    if (window_rounds <= 0 || buff_rounds <= 0) {
        return EffectResult::kOk;    
    }
    const int start = ctx->round_effect_start_round(owner, window_rounds,
                                                    EffectWindowKind::InRounds);
    const int expire = start + window_rounds;
     
    const int duration = (start - ctx->roundCount) + window_rounds;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, duration,  false,
        [owner, opp, buff_rounds, start, expire](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            if (ev.actor != opp || ev.used_attribute) {
                return;    
            }
            const auto seen = c->plugin_storage.find(k493SeenAuditBase + owner);
            c->plugin_storage[k493SeenAuditBase + owner] =
                (seen == c->plugin_storage.end() ? 0 : any_int_or(seen->second, 0)) + 1;
             
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner, 493, buff_rounds,
                                        {owner, opp}, &must_crit_tick);
            const auto trg = c->plugin_storage.find(k493TriggerAuditBase + owner);
            c->plugin_storage[k493TriggerAuditBase + owner] =
                (trg == c->plugin_storage.end() ? 0 : any_int_or(trg->second, 0)) + 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(623, effect_623_clear_drops_must_crit)
SKILL_EFFECT(493, effect_493_opp_attack_must_crit)
