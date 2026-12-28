 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

namespace {

 
constexpr int k1459AuditBase = 1014590000;    
constexpr int k1799AuditBase = 1017990000;    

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

 
 
 
void k457_fire(BattleContext* ctx, int self, int opp, int effect_id, int audit_base,
               int chance, int anomaly, int ticket_param, bool attribute_ticket) {
     
    int result_code = -1;
    bool landed = false;
    if (attribute_ticket && !acting_side_is_first(ctx)) return;
    if (g_core && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, anomaly, random_anomaly_duration(), self, chance,
            ChanceSource::Skill);
        result_code = static_cast<int>(r);
        landed = anomaly_triggered(r);
    } else {
        set_storage_int_local(ctx, audit_key_of(audit_base, self, 9), 2);
        return;
    }
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 0), landed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 4), result_code);
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 8),
                          storage_int_local(ctx, audit_key_of(audit_base, self, 8)) + 1);
    if (landed) {
         
        set_storage_int_local(ctx, audit_key_of(audit_base, self, 1), 0);
        return;
    }
    if (ticket_param <= 0 || !g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(audit_base, self, 1), 0);
        return;
    }
     
     
    (void)g_core->seal_skill(ctx,  self,  opp,  effect_id,
                              attribute_ticket,  !attribute_ticket,
                              attribute_ticket ? 0 : ticket_param,
                              attribute_ticket ? ticket_param : 0,
                              false,
                              -1, EffectScope::ON_STAGE,
                              false,
                              100,    
                              false);
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 1), 1);
    set_storage_int_local(ctx, audit_key_of(audit_base, self, 3), ticket_param);
}

 
 
EffectResult effect_1459_first_chance_anomaly_or_attr_seal(BattleContext* ctx,
                                                           const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1459, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1459, args,
                     "1459 布局=[owner,target,%,异常码,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1459,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100 && rounds > 0, 1459, args,
                     "需要 概率∈[0,100]、回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1459, args,
                     "需要 异常码 ∈ [0,43]");
    k457_fire(ctx, self, opp,  1459, k1459AuditBase,
              chance, anomaly, rounds,
               true);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1799_second_chance_anomaly_or_attack_seal(BattleContext* ctx,
                                                              const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1799, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1799, args,
                     "1799 布局=[owner,target,%,异常码,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int counts = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1799,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100 && counts > 0, 1799, args,
                     "需要 概率∈[0,100]、次数>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1799, args,
                     "需要 异常码 ∈ [0,43]");
     
    if (acting_side_is_first(ctx)) return EffectResult::kOk;
    k457_fire(ctx, self, opp,  1799, k1799AuditBase, chance, anomaly, counts,
               false);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1459, effect_1459_first_chance_anomaly_or_attr_seal)
SKILL_EFFECT(1799, effect_1799_second_chance_anomaly_or_attack_seal)
