 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdint>

namespace {

EffectResult effect_2137_anomaly_round_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2137, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2137, args,
                     "2137 布局=[owner,target,每回合增伤%,封顶%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_round = args.int_args[2];
    const int cap = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 2137, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(per_round >= 0 && cap >= 0
                         && cap <= std::numeric_limits<int>::max() - 100,
                     2137, args, "需要非负步长/封顶，封顶可安全加100");
    if (per_round == 0 || cap == 0 || !g_core || !g_core->has_active_anomaly
        || !g_core->get_abnormal_status_end_round) {
        return EffectResult::kOk;
    }

    int bonus = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!g_core->has_active_anomaly(ctx, owner, id)) {
            continue;
        }
        const std::int64_t remaining = std::max<std::int64_t>(
            0, static_cast<std::int64_t>(g_core->get_abnormal_status_end_round(ctx, owner, id))
                   - ctx->roundCount);
        bonus = static_cast<int>(std::min<std::int64_t>(
            cap, bonus + remaining * per_round));
    }
    return effect_set_damage_amp(ctx, EffectArgs(std::vector<int>{owner, target, bonus}));
}

}   

SKILL_EFFECT(2137, effect_2137_anomaly_round_amp)
