 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991059000;    

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
 
EffectResult effect_59_self_destruct_relay_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 59, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 59, args,
                     "59 布局=[owner,target,stat1,stat2]");
    const int self = args.int_args[0];
    const int stat1 = args.int_args[2];
    const int stat2 = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 59, args, "owner 越界");
    EFFECT_ARG_GUARD(stat1 >= 0 && stat1 < 6 && stat2 >= 0 && stat2 < 6, 59, args,
                     "能力下标须在 [0,5]");
    if (!g_core || !g_core->defeat_pet) {
        return EffectResult::kOk;
    }

    ctx->plugin_storage[kAuditBase + self] = 0;
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,  0,
         false,
        [self, stat1, stat2](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self || !g_core || !g_core->stat_change) {
                return;    
            }
            const int prev = any_int_or(c->plugin_storage[kAuditBase + self]);
            if (prev != 0) {
                return;    
            }
            (void)g_core->stat_change(c, self, kStatMap[stat1], 1);
            (void)g_core->stat_change(c, self, kStatMap[stat2], 1);
            c->plugin_storage[kAuditBase + self] = 1;
        },
        WatcherScope::TEAM);

     
    const int slot = ctx->on_stage[self];
    ElfPet& me = ctx->seerRobot[self].elfPets[slot];
    if (me.hp <= 0) {
        return EffectResult::kOk;    
    }
    me.hp = 0;
    (void)g_core->defeat_pet(ctx, self, slot, 1 - self, DefeatCause::HP_CONSUME);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(59, effect_59_self_destruct_relay_boost)
