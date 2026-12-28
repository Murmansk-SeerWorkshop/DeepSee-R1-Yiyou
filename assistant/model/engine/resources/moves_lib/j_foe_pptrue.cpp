 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kLostPpAuditBase = 991668100;    
constexpr int kFixedAuditBase = 991668101;     
constexpr int kTrueAuditBase = 991668102;      

void j299_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

}   

 
 
EffectResult effect_1668_foe_lost_pp_fixed_true(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1668, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1668, args,
                     "1668 布局=[owner,target,系数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int coef = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1668, args, "需要 owner/target ∈ {0,1}");
     
    const ElfPet& foe = ctx->getPet(target);
    int lost_pp = 0;
    for (const Skills& sk : foe.skills) {
        if (sk.pp < 0 || sk.maxPP < 0) {
            continue;
        }
        lost_pp += std::max(0, sk.maxPP - sk.pp);
    }
    j299_set_storage(ctx, kLostPpAuditBase + owner, lost_pp);
     
    const int amount = (coef > 0) ? lost_pp * coef : 0;
    j299_set_storage(ctx, kFixedAuditBase + owner, amount);
    j299_set_storage(ctx, kTrueAuditBase + owner, 0);
    if (amount <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
     
    const PinkDamageResolved& r = ctx->resolvedPink;
    if (r.target == target && r.final <= 0 && r.absorbed == 0
        && g_core->deal_true_damage) {
        (void)g_core->deal_true_damage(ctx, target, r.raw, owner);
        j299_set_storage(ctx, kTrueAuditBase + owner, r.raw);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1668, effect_1668_foe_lost_pp_fixed_true)
