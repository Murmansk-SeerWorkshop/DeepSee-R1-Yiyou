 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

EffectResult effect_1935_counted_anomaly_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1935, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1935, args,
                     "1935 布局=[owner,opp,次数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp == 1 - owner, 1935, args,
                     "需要 owner/opp 为对向双方");
    EFFECT_ARG_GUARD(counts > 0, 1935, args, "需要 次数 > 0");

    ctx->rule_center_.grant_reflect_counts(owner, ctx->on_stage[owner], 1935, counts,
                                           EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1935, effect_1935_counted_anomaly_reflect)
