 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k429KeyBase = 990543290;    

 
 
EffectResult effect_429_combo_ramp_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 429, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 429, args,
                     "429 布局=[owner,target,base,step,cap]（int_count>=5）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     429, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base > 0 && step > 0 && cap > 0, 429, args, "需要 base/step/cap > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    if (slot < 0 || slot >= 5) {
        return EffectResult::kOk;
    }
    const int skill_id = ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id;
    if (skill_id <= 0) {
        return EffectResult::kOk;
    }
    const int kLastKey = k429KeyBase + owner * 3;
    const int seq_now = ctx->skill_use_seq[owner];
    int last_seq = -1;
    int last_skill = -1;
    int count = 0;
    if (ctx->plugin_storage.count(kLastKey)) {
        last_seq = any_int_or(ctx->plugin_storage[kLastKey]);
        last_skill = any_int_or(ctx->plugin_storage[kLastKey + 1]);
        count = any_int_or(ctx->plugin_storage[kLastKey + 2]);
    }
    const bool consecutive =
        (last_seq >= 0 && seq_now == last_seq + 1 && last_skill == skill_id);
    count = consecutive ? count + 1 : 1;
    ctx->plugin_storage[kLastKey] = seq_now;
    ctx->plugin_storage[kLastKey + 1] = skill_id;
    ctx->plugin_storage[kLastKey + 2] = count;
    const int amount = std::min(base + (count - 1) * step, cap);    
    (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_162_anomaly_bonus_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 162, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 162, args,
                     "162 布局=[owner,target,附加点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     162, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 162, args, "需要 附加点数 > 0");
    if (!g_core || !g_core->deal_pink_damage || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    bool foe_anomaly = false;    
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            foe_anomaly = true;
            break;
        }
    }
    if (!foe_anomaly) {
        return EffectResult::kOk;    
    }
    (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(429, effect_429_combo_ramp_fixed);
SKILL_EFFECT(162, effect_162_anomaly_bonus_fixed);
