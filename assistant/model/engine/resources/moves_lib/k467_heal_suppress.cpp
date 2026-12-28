 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2128AuditBase = 1021280000;    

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

 
 
bool k467_has_any_anomaly(BattleContext* ctx, int target) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;    
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            return true;
        }
    }
    return false;
}

 
 
 
EffectResult k467_2128_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    const int orig = args.int_args[4];
    const int arm = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 6),
                          storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 6)) + 1);
    if (ctx->roundCount > arm + rounds - 1) {
         
        ctx->heal_mod_pct[opp] = orig;
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 1), 2);
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 2), ctx->roundCount);
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 8), 0);
        return EffectResult::kOk;
    }
     
    const bool opp_clean = !k467_has_any_anomaly(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 0), opp_clean ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 2), ctx->roundCount);
    if (opp_clean) {
        ctx->heal_mod_pct[opp] = orig - pct;    
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 1), 1);
    } else {
        ctx->heal_mod_pct[opp] = orig;          
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, owner, 1), 0);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2128_conditional_heal_suppress(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2128, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2128, args,
                     "2128 布局=[owner,target,回合,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2128,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0 && pct <= 100, 2128, args,
                     "需要 回合>0、%∈[0,100]（0%=关闸档，在位即消费）");
    if (!g_core || !g_core->has_active_anomaly) {
        set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 3), pct);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 4), rounds);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 6), 0);    
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 7),
                          storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 7)) + 1);
     
    const bool live = storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 8)) == 1;
     
    const bool opp_clean = !k467_has_any_anomaly(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 0), opp_clean ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 2), ctx->roundCount);
    if (!opp_clean) {
        if (!live) {
            set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 8), 0);
        }
        return EffectResult::kOk;    
    }
     
     
    const int orig = live ? storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 5))
                          : ctx->heal_mod_pct[opp];
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 8), 1);
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 5), orig);
    ctx->heal_mod_pct[opp] = orig - pct;    
    set_storage_int_local(ctx, audit_key_of(k2128AuditBase, self, 1), 1);
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, self,  2128,
                          rounds + 1,
                          {self, opp, rounds, pct, orig, ctx->roundCount},
                          &k467_2128_tick);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2128, effect_2128_conditional_heal_suppress)
