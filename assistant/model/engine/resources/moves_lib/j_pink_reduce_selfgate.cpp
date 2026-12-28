 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "counted_damage.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int kNode1169Dispel = 990116901;

 
EffectResult j64_dispel_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->dispel_active_anomalies || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    (void)g_core->dispel_active_anomalies(c, a.int_args[0]);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1121_pink_reduce_counts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1121, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1121, args,
                     "1121 布局=[owner,target,counts,pct]");
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1121, args, "owner 越界");
    EFFECT_ARG_GUARD(counts > 0 && pct > 0 && pct <= 100, 1121, args,
                     "需要 次数>0 且 0<减伤≤100");
    if (!counted_damage::arm(ctx, self, 1121, counts, pct)) return EffectResult::kOk;
    ctx->register_pink_damage_effect(
        PinkDamagePhase::REDUCE_EXTRA, self,
        [](BattleContext* c, int owner) {
            auto& p = c->resolvedPink;
            if (p.target != owner || p.final <= 0) return;
            auto* charge = counted_damage::pending(c, owner, 1121);
            if (!charge) return;
            --charge->first;
            p.final = p.final * (100 - charge->second) / 100;
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1169_self_anomaly_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1169, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1169, args,
                     "1169 布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1169, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0, 1169, args, "需要 pct>0");
    if (!ctx->has_any_active_abnormal_status(self)) {
        return EffectResult::kOk;    
    }
     
    EffectArgs tick_args(std::vector<int>{self, 1 - self, pct});
    (void)effect_set_damage_amp_extra(ctx, tick_args);
     
    register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_2, self, kNode1169Dispel,  1,
                          {self}, &j64_dispel_tick);
    return EffectResult::kOk;
}

SKILL_EFFECT(1121, effect_1121_pink_reduce_counts)
SKILL_EFFECT(1169, effect_1169_self_anomaly_amp)

namespace { constexpr int kCharges1121 = counted_damage::key(1121); }
STATE_DISPLAY_FN(kCharges1121, "固定及百分比减伤剩余次数", counted_damage::display)
