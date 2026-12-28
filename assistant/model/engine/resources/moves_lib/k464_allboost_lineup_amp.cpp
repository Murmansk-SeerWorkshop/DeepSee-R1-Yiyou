 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
 
 
 
 
constexpr int k1669AuditBase = 1016690000;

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

 
inline int lineup_alive_count(const BattleContext* ctx, int owner) {
    int alive = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->seerRobot[owner].elfPets[slot].hp > 0) {
            ++alive;
        }
    }
    return alive;
}

 
 
EffectResult effect_1669_allboost_lineup_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1669, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1669, args,
                     "1669 布局=[owner,target,全属性+量,翻倍百分点]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1669, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base >= 0 && pct >= 0, 1669, args,
                     "需要 全属性+量/翻倍百分点 >= 0（显式 0 关闸档在位即消费）");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }

     
    const int alive = lineup_alive_count(ctx, owner);
    const int chance = std::min(100, alive * pct);
    const int total = roll_skill_percent(*ctx, 1669, 0, owner, target, chance) ? 2 * base : base;

    if (total != 0) {
        all_stats_up(ctx, owner, total);
    }

     
    set_storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 0), alive);
    set_storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 1), total);
    set_storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 2), base);
    set_storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 3), pct);
    set_storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 4),
                          storage_int_local(ctx, audit_key_of(k1669AuditBase, owner, 4)) + 1);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1669, effect_1669_allboost_lineup_amp)
