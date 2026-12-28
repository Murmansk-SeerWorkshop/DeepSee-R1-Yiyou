 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1141AuditBase = 1011410000;

inline int key1141(int owner, int slot) {
    return k1141AuditBase + owner * 16 + slot;
}

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
bool k424_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED;
}

}   

 
 
 
 
 
 
 
EffectResult effect_1141_combo_perhit_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1141, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 1141, args,
                     "1141 布局=[owner,opp,下限,上限,概率1,异常码1,阈值,概率2,异常码2]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance1 = args.int_args[4];
    const int anomaly1 = args.int_args[5];
    const int threshold = args.int_args[6];
    const int chance2 = args.int_args[7];
    const int anomaly2 = args.int_args[8];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1141, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(chance1 >= 0 && chance1 <= 100 && chance2 >= 0 && chance2 <= 100,
                     1141, args, "需要 两支概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly1)
                         && is_valid_abnormal_status_id(anomaly2),
                     1141, args, "需要 两支异常码 ∈ [0,43]");

     
    set_storage_int_local(ctx, key1141(owner, 0), chance1);
    set_storage_int_local(ctx, key1141(owner, 1), anomaly1);
    set_storage_int_local(ctx, key1141(owner, 2), threshold);
    set_storage_int_local(ctx, key1141(owner, 3), chance2);
    set_storage_int_local(ctx, key1141(owner, 4), anomaly2);
    set_storage_int_local(ctx, key1141(owner, 5), -1);
    set_storage_int_local(ctx, key1141(owner, 6), -1);
    set_storage_int_local(ctx, key1141(owner, 9), -1);
    set_storage_int_local(ctx, key1141(owner, 10), -1);
    set_storage_int_local(ctx, key1141(owner, 11), -1);

    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
     
    ctx->ws.combo_hit_hook[owner] = [owner, chance1, anomaly1, threshold, chance2,
                                     anomaly2](BattleContext* c, int) {
        const int defender = c->resolvedDamage.defenderId;
        if (defender < 0 || defender > 1) {
            return;
        }
        const int hits = c->resolvedDamage.hitCount;
        const bool low = hits < threshold;
        const int chance = low ? chance2 : chance1;
        const int anomaly = low ? anomaly2 : anomaly1;
        set_storage_int_local(c, key1141(owner, 5), hits);
        set_storage_int_local(c, key1141(owner, 6), low ? 1 : 0);
        set_storage_int_local(c, key1141(owner, 10), anomaly);
        set_storage_int_local(c, key1141(owner, 11), chance);
        set_storage_int_local(c, key1141(owner, 7),
                              storage_int_local(c, key1141(owner, 7), 0) + 1);
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, defender, anomaly, random_anomaly_duration(), owner, chance,
            ChanceSource::Skill);
        set_storage_int_local(c, key1141(owner, 9), static_cast<int>(r));
        if (r == ApplyAnomalyResult::TARGET_IMMUNE) {
            set_storage_int_local(c, key1141(owner, 12),
                                  storage_int_local(c, key1141(owner, 12), 0) + 1);
        }
        if (k424_landed(r)) {
            set_storage_int_local(c, key1141(owner, 8),
                                  storage_int_local(c, key1141(owner, 8), 0) + 1);
        }
    };
    return EffectResult::kOk;
}

SKILL_EFFECT(1141, effect_1141_combo_perhit_anomaly)

 
 
 
 
 
 
 
 
 
