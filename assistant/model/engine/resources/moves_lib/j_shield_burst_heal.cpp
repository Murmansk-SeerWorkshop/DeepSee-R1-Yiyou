 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1662ConsumedAuditBase = 991662000;   
constexpr int k1662HealAuditBase = 991662100;       
constexpr int k1537ConsumedAuditBase = 991537000;   
constexpr int k1537DamageAuditBase = 991537100;     

 
 
EffectResult effect_1662_shield_burst_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1662, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1662, args,
                     "1662 布局=[owner,target]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1662, args,
                     "需要 owner/target ∈ {0,1}");
    int broken = 0;
    const int total = ctx->getPet(self).shield_bank_.total();
    const int consumed = total > 0 ? ctx->getPet(self).shield_bank_.consume(total, &broken) : 0;
    for (int i = 0; i < broken; ++i) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, -1, self});
    }
    ctx->plugin_storage[k1662ConsumedAuditBase + self] = consumed;
    ctx->plugin_storage[k1662HealAuditBase + self] = 0;
    if (consumed <= 0) {
        return EffectResult::kOk;    
    }
    const int foe_before = ctx->getPet(opp).hp;
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, consumed);
    }
    if (ctx->getPet(opp).hp == foe_before && g_core && g_core->heal_amount) {
        const int self_before = ctx->getPet(self).hp;
        (void)g_core->heal_amount(ctx, self, consumed);
        ctx->plugin_storage[k1662HealAuditBase + self] = ctx->getPet(self).hp - self_before;
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1537_hood_burst_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1537, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1537, args,
                     "1537 布局=[owner,target,阈值]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1537, args,
                     "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(threshold >= 0, 1537, args, "需要 阈值 >= 0");
    int broken = 0;
    const int total = ctx->getPet(self).hood_bank_.total();
    const int consumed = total > 0 ? ctx->getPet(self).hood_bank_.consume(total, &broken) : 0;
    for (int i = 0; i < broken; ++i) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, -1, self});
    }
    const int damage = consumed * (consumed < threshold ? 2 : 1);
    ctx->plugin_storage[k1537ConsumedAuditBase + self] = consumed;
    ctx->plugin_storage[k1537DamageAuditBase + self] = damage;
    if (damage <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, damage);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1662, effect_1662_shield_burst_heal)
SKILL_EFFECT(1537, effect_1537_hood_burst_double)
