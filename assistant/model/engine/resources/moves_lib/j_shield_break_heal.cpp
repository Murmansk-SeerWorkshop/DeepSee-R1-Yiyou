 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1753ArmedBase = 990175300;    

 
 
EffectResult effect_1753_shield_break_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1753, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1753, args,
                     "1753 布局=[owner,target,盾点,分母]");
    const int self = args.int_args[0];
    const int shield = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1753, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(shield > 0 && denom > 0, 1753, args, "需要 盾点/分母 > 0");
    ctx->getPet(self).shield_bank_.add( 0, shield,  1753,
                                        0);
     
    ctx->plugin_storage[k1753ArmedBase + self] = 1;
    const int slot = ctx->executing_skill_slot(self);
    bool paired = false;
    if (slot >= 0 && slot < 5)
        for (const auto& effect : ctx->getPet(self).skills[slot].rawEffectRecords)
            paired |= effect.effect_id == 1809;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, self, ctx->roundCount,  0,
         false,
        [self, denom, paired](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->heal_amount) {
                return;
            }
             
            if (paired && c->getPet(self).shield_bank_.quantity_of(1753) > 0) return;
            const int key = k1753ArmedBase + self;
            const auto it = c->plugin_storage.find(key);
            if (it == c->plugin_storage.end() || any_int_or(it->second) != 1) {
                return;    
            }
            c->plugin_storage.erase(key);
            (void)heal_max_hp_fraction(c, self, denom);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);   
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1753, effect_1753_shield_break_heal)
