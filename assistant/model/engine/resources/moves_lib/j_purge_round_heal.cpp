 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

constexpr int kAuditBreak = 991877100;    
constexpr int kAuditHeal = 991877200;     
constexpr int kAuditDrain = 991877300;    

 
 
EffectResult effect_1877_purge_heal_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1877, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1877, args,
                     "1877 布局=[owner,target,恢复点数,吸取点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int heal = args.int_args[2];
    const int drain = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1877, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(heal >= 0, 1877, args, "需要 恢复点数 >= 0");
    EFFECT_ARG_GUARD(drain >= 0, 1877, args, "需要 吸取点数 >= 0");

    int break_state = 0;    
    if (g_core && g_core->break_round_effects) {
        const BreakResult r = g_core->break_round_effects(ctx, target);
        if (r == BreakResult::SUCCESS) {
            break_state = 1;
        } else if (r == BreakResult::IMMUNE) {
            break_state = 2;
        }
    }
    ctx->plugin_storage[kAuditBreak + owner] = break_state;

     
    int healed = 0;
    if (heal > 0 && g_core && g_core->heal_amount) {
        const int before = ctx->getPet(owner).hp;
        (void)g_core->heal_amount(ctx, owner, heal);
        healed = ctx->getPet(owner).hp - before;
    }
    ctx->plugin_storage[kAuditHeal + owner] = healed;

     
    int dealt = 0;
    if (break_state == 1) {
        dealt = absorb_hp::take(ctx, owner, target, drain, DamageKind::FIXED).lost;
    }
    ctx->plugin_storage[kAuditDrain + owner] = dealt;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1877, effect_1877_purge_heal_drain)
