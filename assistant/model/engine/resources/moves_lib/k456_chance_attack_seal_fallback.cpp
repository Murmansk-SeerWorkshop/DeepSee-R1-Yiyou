 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <effects/damage_pipeline.h>

namespace {

 
constexpr int k1369AuditBase = 1013690000;    
constexpr int k1196AuditBase = 1011960000;    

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

 
 
bool k456_try_seal_attack(BattleContext* ctx, int self, int opp, int effect_id, int chance) {
     
     
    if (!roll_skill_percent(*ctx, effect_id, 0, self, opp, chance)) {
        return false;
    }
    if (!g_core || !g_core->seal_skill) {
        return true;    
    }
    (void)g_core->seal_skill(ctx,  self,  opp,
                              effect_id,
                              false,  true,
                              0,  1,
                              false,
                              -1, EffectScope::ON_STAGE,
                              false,    
                              100,       
                              false);
    return true;
}

 
void k456_1369_round(BattleContext* ctx, int self, int opp, int chance, int pct) {
    const bool sealed = k456_try_seal_attack(ctx, self, opp,  1369, chance);
    set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 0), sealed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 8)) + 1);
    if (sealed) {
         
        set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 1), 0);
        return;
    }
    if (pct <= 0 || !g_core) {
        set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 1), 0);
        return;
    }
     
     
     
    const int armed_round = ctx->roundCount;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self, pct, armed_round](BattleContext* c, int) {
            if (!c || c->roundCount != armed_round) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            d.reduce_general(pct);
        });
    set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 1), 1);
    set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 3), pct);
}

EffectResult k456_1369_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
     
    k456_1369_round(ctx, args.int_args[0], args.int_args[1], args.int_args[2],
                    args.int_args[3]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1369_chance_attack_seal_or_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1369, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1369, args,
                     "1369 布局=[owner,target,回合,%,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1369,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && chance <= 100 && pct >= 0, 1369,
                     args, "需要 回合>0、概率∈[0,100]、减伤%>=0");
    if (!g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(k1369AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    k456_1369_round(ctx, self, opp, chance, pct);    
    if (rounds > 1) {
         
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self,  1369,
                                    rounds - 1, {self, opp, chance, pct}, &k456_1369_tick);
    }
    return EffectResult::kOk;
}

 
void k456_1196_round(BattleContext* ctx, int self, int opp, int chance, int counts) {
    const bool sealed = k456_try_seal_attack(ctx, self, opp,  1196, chance);
    set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 0), sealed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 8)) + 1);
    if (sealed) {
        set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 1), 0);
        return;
    }
    if (counts <= 0 || !g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 1), 0);
        return;
    }
     
     
    (void)g_core->seal_skill(ctx,  self,  opp,  1196,
                              true,  false,
                              counts,  0,
                              false,
                              -1, EffectScope::ON_STAGE,
                              false,    
                              100,
                              false);
    set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 1), 1);
    set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 3), counts);
}

EffectResult k456_1196_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    k456_1196_round(ctx, args.int_args[0], args.int_args[1], args.int_args[2],
                    args.int_args[3]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1196_chance_attack_seal_or_attr_ticket(BattleContext* ctx,
                                                           const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1196, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1196, args,
                     "1196 布局=[owner,target,回合,%,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int counts = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1196,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && chance <= 100 && counts >= 0, 1196,
                     args, "需要 回合>0、概率∈[0,100]、次数>=0");
    if (!g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(k1196AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    k456_1196_round(ctx, self, opp, chance, counts);    
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self,  1196,
                                    rounds - 1, {self, opp, chance, counts}, &k456_1196_tick);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1369, effect_1369_chance_attack_seal_or_reduce)
SKILL_EFFECT(1196, effect_1196_chance_attack_seal_or_attr_ticket)
