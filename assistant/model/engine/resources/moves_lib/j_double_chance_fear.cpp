 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k460AuditBase = 990460100;    

bool j206_has_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_460_double_chance_fear(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 460, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 460, args,
                     "460 布局=[owner,target,基础概率,额外概率]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int base_pct = args.int_args[2];
    const int extra_pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     460, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base_pct >= 0 && base_pct <= 100 && extra_pct >= 0, 460, args,
                     "需要 基础概率∈(0,100] 且 额外概率≥0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    int pct = base_pct;
    if (j206_has_boost(ctx, opp)) {
        pct = std::min(100, base_pct + extra_pct);    
    }
    const bool rolled = roll_skill_percent(*ctx, 460, 0, self, opp, pct);
    int landed = 0;
    if (rolled) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), self,  100, ChanceSource::Skill);
        landed = (r == ApplyAnomalyResult::SUCCESS
                  || r == ApplyAnomalyResult::DURATION_EXTENDED
                  || r == ApplyAnomalyResult::REPLACED_EXISTING
                  || r == ApplyAnomalyResult::CONVERTED)
                     ? 1
                     : 0;
    }
    ctx->plugin_storage[k460AuditBase + self] = (rolled ? 1000 : 0) + pct;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(460, effect_460_double_chance_fear)
