 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "foe_bound.h"

namespace {

 
constexpr int k2355AuditBase = 1023550000;    
constexpr int k2355WatchBase = 1023550101;    
constexpr int k2355TrigBase  = 1023550102;    
constexpr int k156AuditBase  = 1001560000;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
 
EffectResult effect_2355_anomaly_on_opp_purge(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2355, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2355, args,
                     "2355 布局=[owner,target,窗回合,异常码,异常回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int dur = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2355, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 2355, args, "需要 窗回合 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2355, args,
                     "需要 {1} 为合法异常状态码");
    EFFECT_ARG_GUARD(dur > 0, 2355, args, "需要 异常回合 > 0");
    if (!g_core || !g_core->apply_anomaly) {
        set_storage_int_local(ctx, audit_key_of(k2355AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }

     
    set_storage_int_local(ctx, audit_key_of(k2355AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k2355AuditBase, self, 1), anomaly);
    set_storage_int_local(ctx, audit_key_of(k2355AuditBase, self, 2), dur);

     
     
    const int old_watcher = storage_int_local(ctx, k2355WatchBase + 2 * self);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }

     
     
     
     
    const int start = ctx->round_effect_start_round(self, rounds);
    foe_bound::round(ctx, self, State::BATTLE_ROUND_START, 2355, rounds, start, {opp},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    const int epoch = ctx->round_effect_valid_id[opp];
    const auto on_purge = [self, opp, anomaly, dur, start, epoch](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.target != opp || c->roundCount < start || c->round_effect_valid_id[opp] != epoch + 1) {
            return;
        }
        const int tkey = k2355TrigBase + 2 * self;
        set_storage_int_local(c, tkey, storage_int_local(c, tkey) + 1);
        set_storage_int_local(c, audit_key_of(k2355AuditBase, self, 4),
                              storage_int_local(c, audit_key_of(k2355AuditBase, self, 4)) + 1);
        set_storage_int_local(c, audit_key_of(k2355AuditBase, self, 3), c->roundCount);
        const ApplyAnomalyResult r =
            g_core->apply_anomaly(c,  opp,  anomaly,
                                   dur,  self);
        set_storage_int_local(c, audit_key_of(k2355AuditBase, self, 5),
                              static_cast<int>(r));
    };

    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_BREAK, opp, start, rounds, false, on_purge,
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[opp], 2355, BattleCallbackCopy::Audited);
    set_storage_int_local(ctx, k2355WatchBase + 2 * self, watcher_id);
    return EffectResult::kOk;
}

 
 
int k156_zero_boost_view(BattleContext* ctx, int self, int opp) {
    int mask = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ws.view_levels[opp][i] > 0) {
            ctx->ws.view_levels[opp][i] = 0;    
            mask |= (1 << i);
        }
    }
    set_storage_int_local(ctx, audit_key_of(k156AuditBase, self, 1), mask);
    set_storage_int_local(ctx, audit_key_of(k156AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k156AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k156AuditBase, self, 3)) + 1);
    return mask;
}

EffectResult k156_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
     
    k156_zero_boost_view(ctx, args.int_args[0], args.int_args[1]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_156_boost_invalidate_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 156, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 156, args,
                     "156 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     156, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 156, args, "需要 回合 > 0");

    set_storage_int_local(ctx, audit_key_of(k156AuditBase, self, 0), rounds);
    if (ctx->is_second_mover(self)) {
         
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 156,
                                    rounds, {self, opp}, &k156_tick);
        return EffectResult::kOk;
    }
    k156_zero_boost_view(ctx, self, opp);    
    if (rounds > 1) {
         
         
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self,  156,
                                    rounds - 1, {self, opp}, &k156_tick);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2355, effect_2355_anomaly_on_opp_purge)
SKILL_EFFECT(156, effect_156_boost_invalidate_window)
