 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <effects/damage_pipeline.h>

namespace {

 
constexpr int k1430AuditBase = 1014300000;    
constexpr int k1150AuditBase = 1011500000;    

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

 
bool k474_anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 
 
 
 
 
EffectResult k474_1430_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance2 = args.int_args[1];
    const int anomaly2 = args.int_args[2];
    const int armed_round = args.int_args[3];
    if (owner < 0 || owner > 1 || chance2 < 0 || chance2 > 100
        || !is_valid_abnormal_status_id(anomaly2)) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount <= armed_round) {
        return EffectResult::kOk;    
    }
     
     
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, 1 - owner, anomaly2, random_anomaly_duration(), owner, chance2,
        ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k1430AuditBase, owner, 7),
                          k474_anomaly_landed(r) ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1430AuditBase, owner, 10),
                          static_cast<int>(r));
    set_storage_int_local(ctx, audit_key_of(k1430AuditBase, owner, 9),
                          storage_int_local(ctx, audit_key_of(k1430AuditBase, owner, 9)) + 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1430_low_dmg_chance_anomaly_or_window(BattleContext* ctx,
                                                          const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1430, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 1430, args,
                     "1430 布局=[owner,target,阈值,%,异常码,回合,%,异常码]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int rounds = args.int_args[5];
    const int chance2 = args.int_args[6];
    const int anomaly2 = args.int_args[7];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1430,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && chance >= 0 && chance <= 100 && rounds > 0
                         && chance2 >= 0 && chance2 <= 100, 1430, args,
                     "需要 阈值>0、概率∈[0,100]×2、回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly)
                         && is_valid_abnormal_status_id(anomaly2), 1430, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k1430AuditBase, self, 15), 1);
        return EffectResult::kOk;
    }
     
     
     
    const int armed_round = ctx->roundCount;
    const int seq0 = ctx->skill_use_seq[self];
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, threshold, chance, anomaly, rounds, chance2, anomaly2, armed_round,
         seq0](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            if (c->roundCount != armed_round || c->skill_use_seq[self] != seq0) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || !d.isRed || d.final <= 0) {
                return;    
            }
             
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 11), d.final);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 8),
                                  storage_int_local(c,
                                      audit_key_of(k1430AuditBase, self, 8)) + 1);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 2), c->roundCount);
             
            const bool below = d.final < threshold;
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 6), below ? 1 : 0);
            const auto r = below ? g_core->apply_anomaly_checked(
                c, d.defenderId, anomaly, random_anomaly_duration(), self, chance,
                ChanceSource::Skill) : ApplyAnomalyResult::INVALID_PARAM;
            const bool landed = anomaly_triggered(r);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 0), landed ? 1 : 0);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 5),
                                  static_cast<int>(r));
            if (landed) {
                 
                set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 1), 0);
                return;
            }
             
             
             
             
            const std::vector<int> payload{self, chance2, anomaly2, armed_round};
            for (const State st :
                 {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
                register_next_rounds_effect(c, st, self,  1430, rounds, payload,
                                            &k474_1430_window_tick);
            }
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 1), 1);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 3), rounds);
            set_storage_int_local(c, audit_key_of(k1430AuditBase, self, 4), chance2);
        });
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1150_purge_then_stat_delta_row(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1150, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 1150, args,
                     "1150 布局=[owner,target,六槽delta（官方序）]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1150,
                     args, "需要 owner/target ∈ {0,1}");
     
    for (int i = 0; i < 6; ++i) {
        EFFECT_ARG_GUARD(args.int_args[2 + i] >= -6 && args.int_args[2 + i] <= 6, 1150, args,
                         "需要 六槽 delta ∈ [-6,6]");
    }
    if (ctx->getPet(opp).hp <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 15), 1);
        return EffectResult::kOk;
    }
     
     
    int cleared = 0;
    if (g_core && g_core->clear_stat_boosts_as) {
        cleared = g_core->clear_stat_boosts_as(ctx, opp, owner);
    } else if (g_core && g_core->clear_stat_boosts) {
        cleared = g_core->clear_stat_boosts(ctx, opp);
    }
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 0), cleared);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 1), cleared > 0 ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 3),
                          storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 3)) + 1);
    if (cleared <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 4), -1);
        set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 5), -1);
        set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 6), 0);
        set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 7), 0);
        return EffectResult::kOk;
    }
     
    constexpr int kRowToEngine[6] = {0, 2, 1, 3, 4, 5};
    int drop_code = -1;
    int change_code = -1;
    int drops = 0;
    int changes = 0;
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta == 0) {
            continue;    
        }
        const int slot = kRowToEngine[i];
        if (delta < 0) {
             
            if (g_core && g_core->stat_drop) {
                drop_code = static_cast<int>(
                    g_core->stat_drop(ctx, opp, slot, -delta, owner));
                ++drops;
            }
        } else {
             
             
            if (g_core && g_core->stat_change) {
                change_code = static_cast<int>(
                    g_core->stat_change(ctx, opp, slot, delta));
                ++changes;
            }
        }
    }
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 4), drop_code);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 5), change_code);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 6), drops);
    set_storage_int_local(ctx, audit_key_of(k1150AuditBase, owner, 7), changes);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1430, effect_1430_low_dmg_chance_anomaly_or_window)
SKILL_EFFECT(1150, effect_1150_purge_then_stat_delta_row)
