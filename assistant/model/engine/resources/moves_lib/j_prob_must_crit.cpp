 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

constexpr int k1429RollBase   = 991429100;    
constexpr int k1429ResultBase = 991429110;    
constexpr int k1429PctBase    = 991429120;    
constexpr int k1420AuditBase  = 991420100;    

 
bool has_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1429_crit_or_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1429, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1429, args,
                     "1429 布局=[owner,target,异常概率,官方异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1429, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1429, args,
                     "需要合法官方异常 id");

    const bool crit = roll_skill_percent(*ctx, 1429, 0, owner, target, 50);
    ctx->plugin_storage[k1429RollBase + owner] = crit ? 1 : 0;
    if (crit) {
         
        ctx->crit_happened[owner] = true;
        ctx->plugin_storage[k1429ResultBase + owner] = -1;
        return EffectResult::kOk;
    }
     
    ctx->plugin_storage[k1429PctBase + owner] = pct;
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, pct, ChanceSource::Skill);
    ctx->plugin_storage[k1429ResultBase + owner] = static_cast<int>(r);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1420_boosted_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1420, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1420, args,
                     "1420 布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1,
                     1420, args, "需要 owner/target ∈ {0,1}");
    if (!has_boost(ctx, owner)) {
        ctx->plugin_storage[k1420AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    const bool crit = roll_skill_percent(*ctx, 1420, 0, owner, target, 50);
    ctx->plugin_storage[k1420AuditBase + owner] = crit ? 1 : 0;
    if (crit) {
        ctx->crit_happened[owner] = true;
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1429, effect_1429_crit_or_anomaly)
SKILL_EFFECT(1420, effect_1420_boosted_crit)
