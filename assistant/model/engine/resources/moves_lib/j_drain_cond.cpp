 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
EffectResult effect_1257_no_anomaly_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1257, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1257, args,
                     "布局=[owner,target,denom]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1, 1257, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(denom > 0, 1257, args, "需要 denom>0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    if (ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(ctx, self, target, denom);
    return EffectResult::kOk;
}

 
EffectResult effect_1109_boost_lost_drain_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1109, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1109, args,
                     "布局=[owner,target,rounds,denom]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1109, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 1109, args, "需要 rounds>0 && denom>0");
    if (!g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, self, 1109, EventType::EVENT_STAT_BOOSTS_LOST, rounds,
        [self, denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->drain_hp) {
                return;
            }
             
            if (ev.target != self || ev.stat_loss_kind != 0) {
                return;
            }
             
            constexpr auto st = State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END;
            Effect e(1109, 0, self, 1, EffectArgs(std::vector<int>{self, 1 - self, denom}),
                     [](BattleContext* b, const EffectArgs& a) {
                         (void)g_core->drain_hp(b, a.int_args[0], a.int_args[1], a.int_args[2]);
                         return EffectResult::kOk;
                     });
            auto entry = std::make_unique<ContinuousEffect>(e, st, self, 1, c->roundCount);
            entry->source_id_ = 1109;
            c->register_skill_effect(st, self, std::move(entry));
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1290_heal_lowhp_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1290, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1290, args,
                     "布局=[owner,target,heal_denom,thresh_denom]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int heal_denom = args.int_args[2];
    const int thresh_denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 1290, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(heal_denom > 0 && thresh_denom > 0, 1290, args,
                     "需要 两分母 > 0");
    if (!g_core || !g_core->heal_amount || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int hp_before = ctx->getPet(self).hp;
    const int healed = heal_max_hp_fraction(ctx, self, heal_denom);
     
    if (hp_before >= max_hp_of(ctx, self) / thresh_denom || healed <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->fixed_damage(ctx, opp, healed);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1257, effect_1257_no_anomaly_drain)
SKILL_EFFECT(1109, effect_1109_boost_lost_drain_window)
SKILL_EFFECT(1290, effect_1290_heal_lowhp_fixed)
