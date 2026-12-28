 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1575AuditBase = 1015750000;    
constexpr int k1855AuditBase = 1018550000;    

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

 
inline int k462_pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
bool k462_has_no_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

 
 
 
 
 
 
 
 
 
inline bool k462_is_second_mover_at_round_end(const BattleContext* ctx, int owner) {
    switch (ctx->preemptive_right) {
        case PreemptiveRight::SEER_ROBOT_1:
            return owner == 1;
        case PreemptiveRight::SEER_ROBOT_2:
            return owner == 0;
        default:
            return false;
    }
}

 
 
 
 
 
 
EffectResult k462_1575_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int start = args.int_args[3];
    const int rounds = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 8)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 5), ctx->roundCount);
    if (ctx->roundCount < start || ctx->roundCount >= start + rounds) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(ctx, owner) || !k462_is_second_mover_at_round_end(ctx, owner)) {
        set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 0), 0);
        return EffectResult::kOk;    
    }
     
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner,  100,
        ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 0), 1);
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 4), static_cast<int>(r));
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 1),
                          storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 1)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, owner, 2), ctx->roundCount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1575_second_move_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1575, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1575, args,
                     "1575 布局=[owner,target,回合,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1575,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1575, args, "需要 回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1575, args,
                     "需要 异常码 ∈ [0,43]");
     
     
     
    set_storage_int_local(ctx, audit_key_of(k1575AuditBase, self, 3), rounds);
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_END, self,  1575,
                                      rounds,
                                      {self, opp, anomaly, ctx->roundCount + 1, rounds},
                                      &k462_1575_tick);
    return EffectResult::kOk;
}

 
 
 
void k462_1855_apply_once(BattleContext* ctx, int owner, int opp, int heal_denom,
                          int dmg_denom) {
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 3), heal_denom);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 5), dmg_denom);
     
     
    if (heal_denom > 0 && g_core && g_core->heal_amount) {
        const int amount = k462_pet_max_hp(ctx->getPet(owner)) / heal_denom;
        const HealResult hr = g_core->heal_amount(ctx, owner, amount);
        set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 0),
                              hr == HealResult::SUCCESS ? 1 : 0);
        set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 4),
                              static_cast<int>(hr));
    }
     
     
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 9), 2);
        return;
    }
    if (dmg_denom <= 0 || !k462_has_no_boost(ctx, owner)) {
        set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 1), 0);
        return;    
    }
    const int amount = k462_pet_max_hp(ctx->getPet(opp)) / dmg_denom;
    const FixedDamageResult fr = g_core->deal_pink_damage(ctx, opp, amount,
                                                          DamageKind::PERCENT_VALUE, owner);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 1), 1);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 6), amount);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 7), static_cast<int>(fr));
}

EffectResult k462_1855_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int heal_denom = args.int_args[2];
    const int dmg_denom = args.int_args[3];
    const int cast_round = args.int_args[4];
    const int rounds = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->roundCount <= cast_round || ctx->roundCount > cast_round + rounds - 1) {
        return EffectResult::kOk;
    }
     
    if (!executed_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 8),
                          storage_int_local(ctx, audit_key_of(k1855AuditBase, owner, 8)) + 1);
    k462_1855_apply_once(ctx, owner, opp, heal_denom, dmg_denom);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1855_heal_window_conditional_pink(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1855, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1855, args,
                     "1855 布局=[owner,target,回合,回血分母,附加伤分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int heal_denom = args.int_args[3];
    const int dmg_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1855,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && heal_denom >= 0 && dmg_denom >= 0, 1855, args,
                     "需要 回合>0、分母≥0（0=子句关闸，在位即消费）");
     
     
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1855AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1855AuditBase, self, 8)) + 1);
    k462_1855_apply_once(ctx, self, opp, heal_denom, dmg_denom);
     
    if (rounds > 1) {
        (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_END, self,
                                           1855, rounds - 1,
                                          {self, opp, heal_denom, dmg_denom,
                                           ctx->roundCount, rounds},
                                          &k462_1855_tick);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1575, effect_1575_second_move_anomaly_window)
SKILL_EFFECT(1855, effect_1855_heal_window_conditional_pink)
