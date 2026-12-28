 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <memory>

namespace {

constexpr int k1202ChargeBase = 990120200;    
constexpr int k1202AuditBase = 990120204;     

 
 
EffectResult effect_1202_low_damage_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1202, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1202, args,
                     "1202 布局=[owner,target,阈值,次数,点数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int times = args.int_args[3];
    const int points = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1202, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && times > 0 && points > 0, 1202, args,
                     "需要 阈值/次数/点数 > 0");

     
     
    auto armed = std::make_shared<bool>(true);
    auto registered_round = std::make_shared<int>(ctx->roundCount);
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, opp, threshold, times, armed, registered_round](BattleContext* c,
                                                               int bucket_owner) {
            if (!c || bucket_owner != self || !*armed) {
                return;
            }
            if (c->roundCount != *registered_round) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || d.defenderId != opp || !d.isRed) {
                return;
            }
            *armed = false;
            c->plugin_storage[k1202AuditBase + self] = d.final;
            if (d.final < threshold) {
                 
                c->plugin_storage[k1202ChargeBase + self] = times;
            }
        });

     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, points](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            auto it = c->plugin_storage.find(k1202ChargeBase + self);
            if (it == c->plugin_storage.end()) {
                return;
            }
            const int left = any_int_or(it->second);
            if (left <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            c->plugin_storage[k1202ChargeBase + self] = left - 1;
            d.final = std::max(0, d.final - points);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1202, effect_1202_low_damage_flat_reduce)
