 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int k1328UsesKeyBase = 990152100;     
constexpr int k1328ChanceAuditBase = 990152200;    
constexpr int k1328ProcAuditBase = 990152300;      

 
 
EffectResult effect_1328_ramp_multiplier(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1328, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1328, args,
                     "1328 布局=[owner,target,base,mult,step,cap]（int_count>=6）");
    const int owner = args.int_args[0];
    const int base = args.int_args[2];
    const int mult = args.int_args[3];
    const int step = args.int_args[4];
    const int cap = args.int_args[5];
    if (owner < 0 || owner > 1 || base < 0 || mult <= 1 || step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    const int skill_id = (slot >= 0 && slot < 5)
                             ? ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id
                             : 0;
    const int key = k1328UsesKeyBase + owner * 40000 + (skill_id % 40000);
    const auto it = ctx->plugin_storage.find(key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[key] = uses;
    const int chance = std::min(base + (uses - 1) * step, cap);    
    ctx->plugin_storage[k1328ChanceAuditBase + owner] = chance;
    const bool proc = roll_skill_percent(*ctx, 1328, 0, owner, args.int_args[1], chance);
    ctx->plugin_storage[k1328ProcAuditBase + owner] = proc ? 1 : 0;
    if (proc) {
        amp_extra(ctx, owner, (mult - 1) * 100);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_768_per_anomaly_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 768, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 768, args,
                     "768 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     768, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 768, args, "需要 固伤 > 0");
    if (!g_core || !g_core->has_active_anomaly || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int kinds = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            ++kinds;    
        }
    }
    if (kinds > 0) {
        (void)g_core->fixed_damage(ctx, target, kinds * fixed);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_848_per_drop_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 848, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 848, args,
                     "848 布局=[owner,target,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     848, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0, 848, args, "需要 固伤 > 0");
    int kinds = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] < 0) {
            ++kinds;    
        }
    }
    if (kinds > 0 && g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, kinds * fixed);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1328, effect_1328_ramp_multiplier)
SKILL_EFFECT(768, effect_768_per_anomaly_fixed)
SKILL_EFFECT(848, effect_848_per_drop_fixed)
