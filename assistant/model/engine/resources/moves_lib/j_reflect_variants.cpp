 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kOfficialAnomalyMax = 43;

 
 
EffectResult effect_1932_reflect_except_one(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1932, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1932, args,
                     "1932 布局=[owner,target,回合,排除码]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int exclude = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1932, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1932, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(exclude >= 0 && exclude <= kOfficialAnomalyMax, 1932, args,
                     "需要 排除码 ∈ [0,43]");
     
    const uint64_t mask = ~(1ULL << exclude);
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         mask,  rounds,
                         1932,  false,
                        EffectScope::ON_STAGE,  0,
                         1932,  ImmunityTier::Modern,
                        [owner,epoch=ctx->round_effect_valid_id[owner]](const BattleContext* b,int){
                            return b->round_effect_valid_id[owner]==epoch;
                        });
    ctx->rule_center_.grant_reflect(owner,  -1,
                                     1932,  owner,
                                    rounds, EffectScope::ON_STAGE, 0,
                                    ctx->round_effect_start_round(owner, rounds));
    return EffectResult::kOk;
}

 
 
EffectResult effect_1687_reflect_control_only(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1687, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1687, args,
                     "1687 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1687, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1687, args, "需要 回合 > 0");
     
    uint64_t mask = 0;
    for (int id = 0; id <= kOfficialAnomalyMax; ++id) {
        if (is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            mask |= 1ULL << id;
        }
    }
    EFFECT_ARG_GUARD(mask != 0, 1687, args, "控制类位集为空——表异常");
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         mask,  rounds,
                         1687,  false,
                        EffectScope::ON_STAGE,  0,
                         1687,  ImmunityTier::Modern,
                        [owner, epoch=ctx->round_effect_valid_id[owner]](const BattleContext* c,int) {
                            return c->round_effect_valid_id[owner]==epoch;
                        });
    ctx->rule_center_.grant_reflect(owner,  -1,
                                     1687,  owner,
                                    rounds, EffectScope::ON_STAGE, 0,
                                    ctx->round_effect_start_round(owner, rounds));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1932, effect_1932_reflect_except_one)
SKILL_EFFECT(1687, effect_1687_reflect_control_only)
