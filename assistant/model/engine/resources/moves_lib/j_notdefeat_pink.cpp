 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k411UsesKeyBase = 990158100;    
constexpr int k411PctAuditBase = 990158200;   

 
bool j58_foe_statused(BattleContext* ctx, int target) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            return true;
        }
    }
    return false;
}

 
bool j58_not_defeated(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return false;
    }
    const int opp = args.int_args[1];
    if (opp < 0 || opp > 1) {
        return false;
    }
    return ctx->getPet(opp).hp > 0;
}

 
void j58_register_after_action(BattleContext* ctx, int owner, int effect_id,
                               std::vector<int> payload, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, effect_id,  1, payload, fn);
    }
}

 
EffectResult j58_752_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (denom <= 0 || !j58_foe_statused(ctx, target)) {
        return EffectResult::kOk;    
    }
    const int max_hp = ctx->getPet(target).numericalBase[NumericalPropertyIndex::HP];
    const int amount = max_hp / denom;
    if (amount > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult j58_1285_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!j58_not_defeated(ctx, args)) {
        return EffectResult::kOk;    
    }
    const int target = args.int_args[1];
    const int reduce = args.int_args[2];
    if (reduce > 0 && g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, reduce);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_752_statused_max_fraction(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 752, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 752, args,
                     "752 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     752, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 752, args, "需要 分母 > 0");
    j58_register_after_action(ctx, owner, 752, {owner, target, denom}, &j58_752_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1285_not_defeat_pp_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1285, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1285, args,
                     "1285 布局=[owner,target,点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int reduce = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1285, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(reduce > 0, 1285, args, "需要 点数 > 0");
    j58_register_after_action(ctx, owner, 1285, {owner, target, reduce}, &j58_1285_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_411_ramp_cur_pct_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 411, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 411, args,
                     "411 布局=[owner,target,base,step,cap]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || base <= 0 || step <= 0
        || cap <= 0) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    const int skill_id = (slot >= 0 && slot < 5)
                             ? ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id
                             : 0;
    const int key = k411UsesKeyBase + owner * 40000 + (skill_id % 40000);
    const auto it = ctx->plugin_storage.find(key);
    int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
     
    auto& previous = ctx->getPet(owner).soulmark_storage[411000000 + skill_id];
    if (any_int_or(previous, -1) + 1 != ctx->skill_use_seq[owner]) uses = 1;
    previous = ctx->skill_use_seq[owner];
    ctx->plugin_storage[key] = uses;
    const int pct = std::min(base + (uses - 1) * step, cap);    
    ctx->plugin_storage[k411PctAuditBase + owner] = pct;
    const int cur = ctx->getPet(target).hp;    
    const int amount = cur * pct / 100;
    if (amount > 0 && cur > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(752, effect_752_statused_max_fraction)
SKILL_EFFECT(1285, effect_1285_not_defeat_pp_reduce)
SKILL_EFFECT(411, effect_411_ramp_cur_pct_pink)
