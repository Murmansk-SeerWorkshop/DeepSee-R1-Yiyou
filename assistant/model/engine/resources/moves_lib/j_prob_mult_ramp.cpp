 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kChanceAuditBase = 991242000;    
constexpr int kProcAuditBase = 991242100;      
constexpr int kMultAuditBase = 991242200;      
constexpr int kMissStreakBase = 991242300;     

 
 
EffectResult effect_1242_prob_mult_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1242, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1242, args,
                     "1242 布局=[owner,target,概率,倍率,递增,未触发倍率]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base = args.int_args[2];
    const int mult = args.int_args[3];
    const int step = args.int_args[4];
    const int esc_mult = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1242, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base >= 0 && base <= 100, 1242, args, "概率须在 [0,100]");
    EFFECT_ARG_GUARD(mult >= 1 && esc_mult >= 1, 1242, args, "倍率须 >= 1");
    EFFECT_ARG_GUARD(step >= 0, 1242, args, "递增须 >= 0");

    const int key = kMissStreakBase + owner;
    const auto it = ctx->plugin_storage.find(key);
    const int streak = std::min(it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second),
                                100);
     
    const int chance = std::min(base + streak * step, 100);
    const int used_mult = (streak > 0) ? esc_mult : mult;
    ctx->plugin_storage[kChanceAuditBase + owner] = chance;
    ctx->plugin_storage[kMultAuditBase + owner] = used_mult;

    const bool proc = roll_skill_percent(*ctx, 1242, 0, owner, opp, chance);
    ctx->plugin_storage[kProcAuditBase + owner] = proc ? 1 : 0;
    if (proc) {
         
        amp_extra(ctx, owner, (used_mult - 1) * 100);
        ctx->plugin_storage[key] = 0;
    } else {
        ctx->plugin_storage[key] = streak + 1;
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1242, effect_1242_prob_mult_ramp)
