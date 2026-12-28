 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k898AuditBase = 1008980000;    

inline int key898(int owner, int slot) { return k898AuditBase + owner * 16 + slot; }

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

 
 
 
 
EffectResult effect_898_gender_cond_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 898, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 898, args,
                     "898 布局=[owner,opp,恢复量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     898, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 898, args, "需要 恢复量 > 0");

    set_storage_int_local(ctx, key898(owner, 0), amount);
    set_storage_int_local(ctx, key898(owner, 6), 0);

     
     
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, key898(owner, 6), 2);
        return EffectResult::kOk;
    }

     
     
    const Gender actual = ctx->getPet(opp).gender;
    set_storage_int_local(ctx, key898(owner, 1), static_cast<int>(actual));
    const bool cond = (actual != Gender::MALE);
    set_storage_int_local(ctx, key898(owner, 2), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, key898(owner, 6), 1);
        return EffectResult::kOk;
    }

     
     
    if (!g_core || !g_core->heal_amount) {
        set_storage_int_local(ctx, key898(owner, 6), 3);
        return EffectResult::kOk;
    }
    const int hp_before = ctx->getPet(owner).hp;
    const HealResult r = g_core->heal_amount(ctx, owner, amount);
    const int hp_after = ctx->getPet(owner).hp;
    set_storage_int_local(ctx, key898(owner, 3), static_cast<int>(r));
    set_storage_int_local(ctx, key898(owner, 4), hp_after - hp_before);
    set_storage_int_local(ctx, key898(owner, 7), hp_after);
    if (r == HealResult::SUCCESS && hp_after - hp_before > 0) {
        set_storage_int_local(ctx, key898(owner, 5),
                              storage_int_local(ctx, key898(owner, 5), 0) + 1);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(898, effect_898_gender_cond_heal)
