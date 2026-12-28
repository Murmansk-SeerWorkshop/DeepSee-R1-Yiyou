 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kFatigue = 7;    

 
constexpr int kUsesKeyBase = 994650100;        
constexpr int kChanceAuditBase = 991465000;    
constexpr int kApplyAuditBase = 991465100;     
constexpr int kUsesAuditBase = 991465200;      

 
 
EffectResult effect_465_fatigue_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 465, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 465, args,
                     "465 布局=[owner,target,基础概率,疲惫回合,递增,上限]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base = args.int_args[2];
    const int duration = args.int_args[3];
    const int step = args.int_args[4];
    const int cap = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     465, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base >= 0 && base <= 100, 465, args, "基础概率须在 [0,100]");
    EFFECT_ARG_GUARD(duration > 0, 465, args, "疲惫回合须 > 0");
    EFFECT_ARG_GUARD(step >= 0, 465, args, "递增须 >= 0");
    EFFECT_ARG_GUARD(cap >= 0 && cap <= 100, 465, args, "上限须在 [0,100]");

     
    const int slot = ctx->executing_skill_slot(owner);
    const int skill_id = (slot >= 0 && slot < 5)
                             ? ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id
                             : 0;
    const int key = kUsesKeyBase + owner * 40000 + (skill_id % 40000);
    const auto it = ctx->plugin_storage.find(key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[key] = uses;
    ctx->plugin_storage[kUsesAuditBase + owner] = uses;

    const int chance = std::min(base + (uses - 1) * step, cap);
    ctx->plugin_storage[kChanceAuditBase + owner] = chance;
    ctx->plugin_storage[kApplyAuditBase + owner] = -1;
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult res =
        g_core->apply_anomaly_checked(ctx, opp, kFatigue, duration, owner, chance,
                                      ChanceSource::Skill);
    ctx->plugin_storage[kApplyAuditBase + owner] = static_cast<int>(res);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(465, effect_465_fatigue_ramp)
