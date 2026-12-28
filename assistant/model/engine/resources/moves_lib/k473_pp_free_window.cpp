 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1559AuditBase = 1015590000;    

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

 
 
bool k473_1559_try_free(BattleContext* ctx, int self, int chance) {
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 1),
                          storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 1)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 5), ctx->roundCount);
     
     
    if (!roll_skill_percent(*ctx, 1559, 0, self, self, chance)) {
        set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 0), 0);
        return false;
    }
    const int before = ctx->ws.skill_pp_cost_multiplier[self];
    ctx->ws.skill_pp_cost_multiplier[self] = 0;
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 0), 1);
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 2),
                          storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 2)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 6), before);
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 10),
                          ctx->ws.skill_pp_cost_multiplier[self]);
    return true;
}

 
 
EffectResult k473_1559_skill_effect_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int chance = args.int_args[1];
    const int cast_round = args.int_args[2];
    const int rounds = args.int_args[3];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
     
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 8)) + 1);
     
     
    if (ctx->roundCount <= cast_round || ctx->roundCount > cast_round + rounds - 1) {
        return EffectResult::kOk;
    }
    (void)k473_1559_try_free(ctx, self, chance);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1559_pp_free_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1559, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1559, args,
                     "1559 布局=[owner,target,回合,%]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1559, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && chance <= 100, 1559, args,
                     "需要 回合>0、概率∈[0,100]（0%=在位消费关闸档）");
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 4), rounds);
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 3), chance);
    const int cast_round = ctx->roundCount;
    set_storage_int_local(ctx, audit_key_of(k1559AuditBase, self, 7), cast_round);
     
     
     
    (void)k473_1559_try_free(ctx, self, chance);
     
     
    if (rounds > 1) {
        for (const State st :
             {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
            (void)register_next_rounds_effect(ctx, st, self,  1559, rounds - 1,
                                              {self, chance, cast_round, rounds},
                                              &k473_1559_skill_effect_tick);
        }
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1559, effect_1559_pp_free_window)
