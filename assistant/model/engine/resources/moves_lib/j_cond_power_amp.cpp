 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k638AuditBase = 996380100;    
constexpr int k758AuditBase = 997580100;    

 
bool j253_has_anomaly(BattleContext* ctx, int side, int anomaly_id) {
    if (!ctx || side < 0 || side > 1 || !g_core || !g_core->has_active_anomaly
        || !is_valid_abnormal_status_id(anomaly_id)) {
        return false;
    }
    return g_core->has_active_anomaly(ctx, side, anomaly_id);
}

 
 
EffectResult effect_638_foe_status_power_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 638, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 638, args,
                     "638 布局=[owner,target,异常码,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     638, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 638, args, "需要合法官方异常 id");
    if (!j253_has_anomaly(ctx, target, anomaly)) {
        ctx->plugin_storage[k638AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k638AuditBase + owner] = pct;       
    const int view = ctx->ws.skill_power_view[owner];
    if (view > 0) {
        ctx->ws.skill_power_view[owner] = view + view * pct / 100;    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_758_either_status_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 758, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 758, args,
                     "758 布局=[owner,target,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     758, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 758, args, "需要合法官方异常 id");

    int mask = 0;
    if (j253_has_anomaly(ctx, owner, anomaly)) {
        mask |= 1;
    }
    if (j253_has_anomaly(ctx, target, anomaly)) {
        mask |= 2;
    }
    ctx->plugin_storage[k758AuditBase + owner] = mask;
    if (mask == 0) {
        return EffectResult::kOk;    
    }
    const int view = ctx->ws.skill_power_view[owner];
    if (view > 0) {
        ctx->ws.skill_power_view[owner] = view * 2;    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(638, effect_638_foe_status_power_up)
SKILL_EFFECT(758, effect_758_either_status_power_double)
