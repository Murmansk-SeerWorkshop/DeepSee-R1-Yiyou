 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k181UsesBase = 990181000;    

 
 
EffectResult effect_181_combo_escalating(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 181, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 181, args,
                     "181 布局=[owner,target,概率,异常码,步长,上限]");
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int step = args.int_args[4];
    const int cap = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     181, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && step > 0 && cap > 0, 181, args,
                     "需要 概率/步长/上限 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 181, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    const int uses_key = k181UsesBase + owner;
    const auto it = ctx->plugin_storage.find(uses_key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[uses_key] = uses;
    const int chance_t = std::min(chance + step * (uses - 1), cap);
     
     
    ctx->plugin_storage[static_cast<unsigned long long>(990181100 + owner)] = chance_t * 100;
    (void)g_core->apply_anomaly_checked(ctx, args.int_args[1], anomaly,
                                        random_anomaly_duration(), owner, chance_t,
                                        ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(181, effect_181_combo_escalating)
