 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditNominal = 991497200;    
constexpr int kAuditHealed = 991497300;     

 
 
EffectResult effect_1497_shield_sum_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1497, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1497, args,
                     "1497 布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1497, args, "需要 owner/target ∈ {0,1}");
    const int nominal = ctx->getPet(owner).shield_bank_.total()
                      + ctx->getPet(target).shield_bank_.total();
    ctx->plugin_storage[kAuditNominal + owner] = nominal;
    int healed = 0;
    if (nominal > 0 && g_core && g_core->heal_amount) {
        const int before = ctx->getPet(owner).hp;
        (void)g_core->heal_amount(ctx, owner, nominal);
        healed = ctx->getPet(owner).hp - before;
    }
    ctx->plugin_storage[kAuditHealed + owner] = healed;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1497, effect_1497_shield_sum_heal)
