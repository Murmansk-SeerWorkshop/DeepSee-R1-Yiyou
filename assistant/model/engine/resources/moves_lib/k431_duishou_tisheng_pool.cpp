 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k184AuditBase = 1001840000;    
constexpr int k418AuditBase = 1004180000;    

inline int key184(int owner, int slot) { return k184AuditBase + owner * 16 + slot; }
inline int key418(int owner, int slot) { return k418AuditBase + owner * 16 + slot; }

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

 
 
 
constexpr int kOfficialStatToSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
bool has_any_positive_level(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
 
 
EffectResult effect_184_opp_boost_cond_self_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 184, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 184, args,
                     "184 布局=[owner,opp,官方码,概率,增量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    const int chance = args.int_args[3];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     184, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(code >= 0 && code < 6, 184, args,
                     "官方码 " + std::to_string(code) + " 越界（0..5）");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 184, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(levels > 0, 184, args, "需要 增量 > 0");

    const int slot = kOfficialStatToSlot[code];
    set_storage_int_local(ctx, key184(owner, 0), code);
    set_storage_int_local(ctx, key184(owner, 1), chance);
    set_storage_int_local(ctx, key184(owner, 2), levels);
    set_storage_int_local(ctx, key184(owner, 3), slot);
    set_storage_int_local(ctx, key184(owner, 8), 0);

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key184(owner, 8), 4);
        return EffectResult::kOk;
    }

     
    const bool cond = has_any_positive_level(ctx, opp);
    set_storage_int_local(ctx, key184(owner, 4), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, key184(owner, 8), 1);
        return EffectResult::kOk;
    }

     
     
    if (chance <= 0) {
        set_storage_int_local(ctx, key184(owner, 5), 0);
        set_storage_int_local(ctx, key184(owner, 8), 3);
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 184, 0, owner, owner, chance)) {
        set_storage_int_local(ctx, key184(owner, 5), 0);
        set_storage_int_local(ctx, key184(owner, 8), 2);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key184(owner, 5), 1);

    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const StatChangeResult r = g_core->stat_change(ctx, owner, slot, levels);
    set_storage_int_local(ctx, key184(owner, 6), static_cast<int>(r));
    if (r == StatChangeResult::SUCCESS) {
        set_storage_int_local(ctx, key184(owner, 7),
                              storage_int_local(ctx, key184(owner, 7), 0) + 1);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_418_opp_boost_cond_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 418, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 418, args,
                     "418 布局=[owner,opp,官方码,有符号增量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     418, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(code >= 0 && code < 6, 418, args,
                     "官方码 " + std::to_string(code) + " 越界（0..5）");
    EFFECT_ARG_GUARD(delta != 0, 418, args, "需要 增量 ≠ 0（0 无语义，数据漂移响亮报错）");

    const int slot = kOfficialStatToSlot[code];
    set_storage_int_local(ctx, key418(owner, 0), code);
    set_storage_int_local(ctx, key418(owner, 1), delta);
    set_storage_int_local(ctx, key418(owner, 2), slot);
    set_storage_int_local(ctx, key418(owner, 6), 0);

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key418(owner, 6), 2);
        return EffectResult::kOk;
    }

     
    const bool cond = has_any_positive_level(ctx, opp);
    set_storage_int_local(ctx, key418(owner, 3), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, key418(owner, 6), 1);
        return EffectResult::kOk;
    }

     
     
     
    if (delta < 0) {
        if (!g_core || !g_core->stat_drop) {
            return EffectResult::kOk;
        }
        const StatDropResult r = g_core->stat_drop(ctx, opp, slot, -delta,  owner);
        set_storage_int_local(ctx, key418(owner, 4), static_cast<int>(r));
        if (r == StatDropResult::SUCCESS) {
            set_storage_int_local(ctx, key418(owner, 5),
                                  storage_int_local(ctx, key418(owner, 5), 0) + 1);
        }
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const StatChangeResult r = g_core->stat_change(ctx, opp, slot, delta);
    set_storage_int_local(ctx, key418(owner, 4), static_cast<int>(r));
    if (r == StatChangeResult::SUCCESS) {
        set_storage_int_local(ctx, key418(owner, 5),
                              storage_int_local(ctx, key418(owner, 5), 0) + 1);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(184, effect_184_opp_boost_cond_self_up)
SKILL_EFFECT(418, effect_418_opp_boost_cond_drop)
