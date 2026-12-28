 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2067AuditBase = 1020670000;    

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

 
 
EffectResult k467_2067_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = pct / 100.0f;
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 0), pct);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 1), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 2),
                          storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 2)) + 1);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult k467_2067_refund_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pp = args.int_args[1];
    const int hp_divisor = args.int_args[2];
    const int start = args.int_args[3];
    const int rounds = args.int_args[4];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
         
        set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
    if (ctx->roundCount != start + rounds - 1) {
        return EffectResult::kOk;    
    }
    if (storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 7), -1) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 9), 3);
        return EffectResult::kOk;    
    }
     
     
     
    int pp_changed = 0;
    if (pp > 0) {
        if (!g_core || !g_core->pp_restore) {
            set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 9), 1);
            return EffectResult::kOk;
        }
        pp_changed = g_core->pp_restore(ctx, owner, pp,  false);
    }
    if (hp_divisor > 0) {
        if (!g_core || !g_core->heal_amount) {
            set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 9), 2);
            return EffectResult::kOk;
        }
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) / hp_divisor);
    }
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 6),
                          storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 7), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, owner, 8), pp_changed);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2067_dodge_window_with_refund(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2067, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2067, args,
                     "2067 布局=[owner,target,回合,%,PP,体力]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    const int pp = args.int_args[4];
    const int hp = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2067,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct >= 0 && pct <= 100 && pp >= 0 && hp >= 0, 2067, args,
                     "需要 回合>0、%∈[0,100]（0%=关闸档在位消费）、PP/体力>=0");
     
     
    ctx->ws.dodge_rate[self] = pct / 100.0f;
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 0), pct);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 1), ctx->roundCount);
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, self,  2067, rounds,
                          {self, opp, pct}, &k467_2067_dodge_tick);
     
     
    const int start_round = ctx->round_effect_start_round(self, rounds,
                                                          EffectWindowKind::InRounds);
    register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, self,  2067, rounds,
                          {self, pp, hp, start_round, rounds}, &k467_2067_refund_tick);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 3), pp);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 4), hp);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 5), rounds);
     
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 2), 0);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 6), 0);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 7), -1);
    set_storage_int_local(ctx, audit_key_of(k2067AuditBase, self, 8), -1);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2067, effect_2067_dodge_window_with_refund)
