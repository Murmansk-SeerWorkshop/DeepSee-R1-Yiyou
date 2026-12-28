 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2230AuditBase = 1022300000;    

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

 
 
inline int k473_pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
bool k473_anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 
void k473_2230_apply_once(BattleContext* ctx, int self, int opp, int heal_denom,
                          int chance, int anomaly) {
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 2), ctx->roundCount);
    int actual = 0;
    if (heal_denom > 0) {
        if (!g_core || !g_core->heal_amount) {
            set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 9), 1);
            return;
        }
        const int amount = k473_pet_max_hp(ctx->getPet(self)) / heal_denom;
        const int hp_before = ctx->getPet(self).hp;
        const HealResult hr = g_core->heal_amount(ctx, self, amount);
        actual = ctx->ws.last_heal_amount[self];
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 13),
                              static_cast<int>(hr));
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 0), actual);
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 14), hp_before);
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 15),
                              ctx->getPet(self).hp);
    } else {
         
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 0), 0);
    }
    if (actual != 0) {
         
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 1), -1);
        return;
    }
     
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 7),
                          storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 7)) + 1);
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 9), 2);
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 1), 0);
        return;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
    const bool landed = k473_anomaly_landed(r);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 1), landed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 10), static_cast<int>(r));
    if (landed) {
        set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 8),
                              storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 8)) + 1);
    }
}

 
 
 
EffectResult k473_2230_skill_effect_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 7) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int heal_denom = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int cast_round = args.int_args[5];
    const int last_round = args.int_args[6];
     
    if (self < 0 || self > 1 || opp != 1 - self ||
        ctx->roundCount <= cast_round || ctx->roundCount > last_round) {
        return EffectResult::kOk;
    }
    k473_2230_apply_once(ctx, self, opp, heal_denom, chance, anomaly);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2230_skill_use_heal_or_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2230, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2230, args,
                     "2230 布局=[owner,target,回合,分母,%,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int heal_denom = args.int_args[3];
    const int chance = args.int_args[4];
    const int anomaly = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2230,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && heal_denom >= 0 && chance >= 0 && chance <= 100, 2230,
                     args, "需要 回合>0、分母>=0（0=子句关闸）、%∈[0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2230, args,
                     "需要 异常码 ∈ [0,43]");
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 12), rounds);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 3), heal_denom);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 4), chance);
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 5), anomaly);
    const int cast_round = ctx->roundCount;
    set_storage_int_local(ctx, audit_key_of(k2230AuditBase, self, 11), cast_round);
    const int start = ctx->round_effect_start_round(self, rounds);
    const bool immediate = start == cast_round;
    if (immediate) k473_2230_apply_once(ctx, self, opp, heal_denom, chance, anomaly);
    const int remaining = rounds - int(immediate);
    if (remaining > 0) {
        for (State st : {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
            register_next_rounds_effect(ctx, st, self, 2230, remaining,
                {self, opp, heal_denom, chance, anomaly, cast_round, cast_round + remaining},
                &k473_2230_skill_effect_tick);
        }
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2230, effect_2230_skill_use_heal_or_anomaly)
