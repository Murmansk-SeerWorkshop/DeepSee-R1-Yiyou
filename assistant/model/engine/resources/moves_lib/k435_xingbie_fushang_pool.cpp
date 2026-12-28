 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k130AuditBase = 1001300000;    

inline int key130(int owner, int slot) { return k130AuditBase + owner * 16 + slot; }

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

}   

 
 
 
 
EffectResult effect_130_gender_cond_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 130, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 130, args,
                     "130 布局=[owner,opp,性别码,固伤量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int gender_code = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     130, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(gender_code == 1 || gender_code == 2, 130, args,
                     "性别码 " + std::to_string(gender_code) + " 越界（官方码 1=雄 / 2=雌；"
                     "BWIKI 效果:130/129/131 三页互证）");
    EFFECT_ARG_GUARD(amount > 0, 130, args, "需要 固伤量 > 0");

     
    const Gender want = (gender_code == 1) ? Gender::MALE : Gender::FEMALE;
    set_storage_int_local(ctx, key130(owner, 0), gender_code);
    set_storage_int_local(ctx, key130(owner, 1), amount);
    set_storage_int_local(ctx, key130(owner, 2), static_cast<int>(want));
    set_storage_int_local(ctx, key130(owner, 7), 0);

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key130(owner, 7), 2);
        return EffectResult::kOk;
    }

     
    const Gender actual = ctx->getPet(opp).gender;
    set_storage_int_local(ctx, key130(owner, 3), static_cast<int>(actual));
    const bool cond = (actual == want);
    set_storage_int_local(ctx, key130(owner, 4), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, key130(owner, 7), 1);
        return EffectResult::kOk;
    }

     
     
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, key130(owner, 7), 3);
        return EffectResult::kOk;
    }
    const FixedDamageResult r =
        g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    set_storage_int_local(ctx, key130(owner, 5), static_cast<int>(r));
    if (r == FixedDamageResult::SUCCESS) {
        set_storage_int_local(ctx, key130(owner, 6),
                              storage_int_local(ctx, key130(owner, 6), 0) + 1);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(130, effect_130_gender_cond_fixed)
