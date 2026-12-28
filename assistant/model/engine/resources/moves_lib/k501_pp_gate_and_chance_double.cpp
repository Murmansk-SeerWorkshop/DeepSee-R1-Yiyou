 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <limits>
#include <numerical-calculation/calculation.h>

namespace {

constexpr int k1555AuditBase = 1015550000;   
constexpr int k1710AuditBase = 1017100000;   

inline int audit_key(int base, int owner, int slot) { return base + owner * 16 + slot; }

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

void bump_use_count(BattleContext* ctx, int base, int owner) {
    const int key = audit_key(base, owner, 8);
    set_storage_int_local(ctx, key, storage_int_local(ctx, key) + 1);
}

 
bool has_any_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
bool has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 
int total_pp(const ElfPet& pet) {
    int sum = 0;
    for (const auto& skill : pet.skills) {
        if (skill.id <= 0 || skill.maxPP <= 0 || skill.pp < 0) {
            continue;
        }
        sum += skill.pp;
    }
    return sum;
}

EffectResult effect_1555_pp_gate_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1555, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1555, args,
                     "1555 布局=[owner,target,PP减量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 1555, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(amount >= 0, 1555, args, "需要 PP 减量非负");
    bump_use_count(ctx, k1555AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 0), amount);
    if (ctx->getPet(owner).hp <= 0 || ctx->getPet(target).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->pp_reduce) {
        set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    if (has_any_boost(ctx, target)) {
        set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 1), 1);
        set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 9), 1);
        return EffectResult::kOk;   
    }
    set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 1), 0);
    const int before = total_pp(ctx->getPet(target));
    const PpReduceResult rc = g_core->pp_reduce(ctx, target, amount);
    const int after = total_pp(ctx->getPet(target));
    set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 3), before - after);
    set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 9), 0);
    if (rc == PpReduceResult::SUCCESS) {
        set_storage_int_local(ctx, audit_key(k1555AuditBase, owner, 2),
                              storage_int_local(ctx, audit_key(k1555AuditBase, owner, 2)) + 1);
    }
    return EffectResult::kOk;
}

EffectResult effect_1710_chance_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1710, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1710, args,
                     "1710 布局=[owner,target,概率%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int percent = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 1710, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(percent >= 0 && percent <= std::numeric_limits<int>::max() / 2, 1710, args,
                     "需要 概率非负且翻倍不溢出");
    if (!executed_skill_is_attack(ctx, owner)) {
        set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 9), 1);
        return EffectResult::kOk;   
    }
    if (!g_core || !g_core->has_active_anomaly) {
        set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 9), 3);
        return EffectResult::kOk;   
    }
    bump_use_count(ctx, k1710AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 0), percent);
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value < 0) {
        set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 9), 2);
        return EffectResult::kOk;   
    }
    const bool foe_anomaly = has_any_anomaly(ctx, target);
    const int effective = foe_anomaly ? percent : percent * 2;
    set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 1), foe_anomaly ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 2), effective);
    const bool hit = roll_skill_percent(*ctx, 1710, 0, owner, target, effective);
    set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 3), hit ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k1710AuditBase, owner, 9), 0);
    if (hit) {
        view = checked_pct_mul(view.value, 100, "effect_1710");   
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1555, effect_1555_pp_gate_reduce)
SKILL_EFFECT(1710, effect_1710_chance_power_double)
