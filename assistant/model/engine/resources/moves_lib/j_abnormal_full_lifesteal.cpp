 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k575AuditBase = 996575100;    

 
 
EffectResult effect_575_abnormal_full_lifesteal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 575, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 575, args,
                     "575 布局=[owner,target]（args_num=0）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     575, args, "需要 owner/target ∈ {0,1}");

    const bool gate = ctx->has_any_active_abnormal_status(target);
    ctx->plugin_storage[k575AuditBase + owner] = gate ? 1 : 0;
    if (!gate) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  1,
         false,
        [owner, target](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.target != target) {
                return;    
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;    
            }
            if (!g_core || !g_core->heal_amount) {
                return;
            }
            (void)g_core->heal_amount(c, owner, ev.amount);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(575, effect_575_abnormal_full_lifesteal);
