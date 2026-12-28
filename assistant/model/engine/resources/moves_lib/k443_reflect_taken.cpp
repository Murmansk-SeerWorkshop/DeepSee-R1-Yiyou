 
 
#include "sv_9ae2271f_counter.h"
#include "common.h"

#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int k929AuditBase = 1092900000;    

inline int audit_key(int owner, int slot) { return k929AuditBase + owner * 16 + slot; }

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

 
 
 
EffectResult effect_929_reflect_round_taken(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 929, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 929, args,
                     "929 布局=[owner,opp,mult]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int mult = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 929,
                     args, "需要 owner/opp ∈ {0,1}");
    set_storage_int_local(ctx, audit_key(owner, 8),
                          storage_int_local(ctx, audit_key(owner, 8), 0) + 1);
    if (mult <= 0) {
         
        set_storage_int_local(ctx, audit_key(owner, 9), 1);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(owner, 9), 2);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        set_storage_int_local(ctx, audit_key(owner, 9), 3);
        return EffectResult::kOk;
    }
     
    const auto* attack = ade_afa3e96e::selected(ctx,owner);
    const bool rewrite = attack && attack->type!=SkillType::Attribute && attack->power==0;
    const int taken = rewrite ? counter66::received(ctx,owner) : ctx->ws.round_taken_attack_damage[owner];
    set_storage_int_local(ctx, audit_key(owner, 0), mult);
    set_storage_int_local(ctx, audit_key(owner, 1), taken);
     
     
    const int reflect = checked_pct_mul(taken, mult * 100 - 100, "929 反弹倍率乘区");
    set_storage_int_local(ctx, audit_key(owner, 2), reflect);
    if (rewrite) counter66::arm(ctx,owner,reflect);
    if (reflect > 0) {
        if (!rewrite) (void)g_core->deal_pink_damage(ctx, opp, reflect, DamageKind::FIXED, owner);
         
         
        const int hp_before = ctx->getPet(owner).hp;
        (void)g_core->heal_amount(ctx, owner, reflect);
        set_storage_int_local(ctx, audit_key(owner, 3), ctx->getPet(owner).hp - hp_before);
    } else {
         
        set_storage_int_local(ctx, audit_key(owner, 2), 0);
        set_storage_int_local(ctx, audit_key(owner, 3), 0);
    }
    set_storage_int_local(ctx, audit_key(owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(929, effect_929_reflect_round_taken)
