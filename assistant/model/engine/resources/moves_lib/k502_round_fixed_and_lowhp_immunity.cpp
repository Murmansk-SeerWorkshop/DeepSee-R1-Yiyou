 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <limits>

namespace {

EffectResult effect_1583_second_round_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1583, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1583, args,
                     "1583布局=[owner,target,每回合固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_round = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && target >= 0 && target < 2 && owner != target,
                     1583, args, "需要不同的双方");
    EFFECT_ARG_GUARD(per_round >= 0 && ctx->roundCount >= 0, 1583, args,
                     "每回合固伤与内核轮号须非负");
    if (acting_side_is_first(ctx) || per_round == 0
        || ctx->getPet(owner).hp <= 0 || ctx->getPet(target).hp <= 0
        || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const long long battle_round = static_cast<long long>(ctx->roundCount) + 1;
    const long long amount = battle_round * per_round;
    EFFECT_ARG_GUARD(amount <= std::numeric_limits<int>::max(), 1583, args,
                     "回合固伤乘积超int");
    (void)g_core->deal_pink_damage(ctx, target, static_cast<int>(amount), DamageKind::FIXED,
                                  owner);
    return EffectResult::kOk;
}

EffectResult effect_1554_lowhp_self_anomaly_and_immunity(BattleContext* ctx,
                                                        const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1554, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1554, args,
                     "1554布局=[owner,target,体力除数,异常码,次数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denominator = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int counts = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && target >= 0 && target < 2 && owner != target,
                     1554, args, "需要不同的双方");
    EFFECT_ARG_GUARD(denominator > 0 && is_valid_abnormal_status_id(anomaly) && counts >= 0,
                     1554, args, "需要正除数、合法异常码及非负次数");
    if (ctx->getPet(owner).hp <= 0
        || static_cast<long long>(ctx->getPet(owner).hp) * denominator >= max_hp_of(ctx, owner)
        || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly(ctx, owner, anomaly, random_anomaly_duration(), owner);
    if (counts > 0) {
         
        g_core->seal_skill(ctx, owner, 1 - owner, 1554, false, true, counts, 0,
                           true, -1, EffectScope::ON_STAGE, false, 100, false);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1583, effect_1583_second_round_fixed)
SKILL_EFFECT(1554, effect_1554_lowhp_self_anomaly_and_immunity)
