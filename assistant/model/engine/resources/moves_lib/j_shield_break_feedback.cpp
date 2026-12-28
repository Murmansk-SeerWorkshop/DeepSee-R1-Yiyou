 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1422ArmedBase = 990142200;    
constexpr int k1661ArmedBase = 990166100;    

 
 
EffectResult effect_1422_hood_break_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1422, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1422, args,
                     "1422 布局=[owner,target,护罩点,回血]");
    const int self = args.int_args[0];
    const int hood = args.int_args[2];
    const int heal = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1422, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(hood > 0 && heal > 0, 1422, args, "需要 护罩点/回血 > 0");
    ctx->getPet(self).hood_bank_.add( 0, hood,  1422,
                                      0);
    ctx->plugin_storage[k1422ArmedBase + self] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, self, ctx->roundCount,  0,
         false,
        [self, heal](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->heal_amount) {
                return;
            }
            const int key = k1422ArmedBase + self;
            const auto it = c->plugin_storage.find(key);
            if (it == c->plugin_storage.end() || any_int_or(it->second) != 1) {
                return;    
            }
            if (c->getPet(self).hood_bank_.total() > 0) {
                return;    
            }
            c->plugin_storage.erase(key);
            (void)g_core->heal_amount(c, self, heal);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);   
    return EffectResult::kOk;
}

 
 
EffectResult effect_1661_shield_break_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1661, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1661, args,
                     "1661 布局=[owner,target,护盾点,概率,异常码]");
    const int self = args.int_args[0];
    const int shield = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1661, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(shield > 0 && chance >= 0 && chance <= 100, 1661, args,
                     "需要 护盾点>0 且 概率∈[0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1661, args,
                     "1661 {2} 异常码超出 0-43");
    const int opp = 1 - self;
    ctx->getPet(self).shield_bank_.add( 0, shield,  1661,
                                        0);
    ctx->plugin_storage[k1661ArmedBase + self] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, self, ctx->roundCount,  0,
         false,
        [self, opp, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            const int key = k1661ArmedBase + self;
            const auto it = c->plugin_storage.find(key);
            if (it == c->plugin_storage.end() || any_int_or(it->second) != 1) {
                return;
            }
            if (c->getPet(self).shield_bank_.total() > 0) {
                return;    
            }
            c->plugin_storage.erase(key);
            (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                                self, chance, ChanceSource::Skill);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);   
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1422, effect_1422_hood_break_heal)
SKILL_EFFECT(1661, effect_1661_shield_break_anomaly)
