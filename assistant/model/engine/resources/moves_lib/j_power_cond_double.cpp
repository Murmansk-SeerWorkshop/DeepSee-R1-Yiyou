 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k129AuditBase = 991290000;   
constexpr int k168AuditBase = 991680000;   

 
bool j289_double_power_view(BattleContext* ctx, int owner) {
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value <= 0) {
        return false;
    }
    view = view.value * 2;    
    return true;
}

 
 
EffectResult effect_129_foe_gender_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 129, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 129, args,
                     "129 布局=[owner,target,性别码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int gender_code = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 129, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(gender_code == 1 || gender_code == 2, 129, args,
                     "性别码 " + std::to_string(gender_code) + " 越界（官方码 1=雄 / 2=雌；"
                     "BWIKI 效果:129/130/131 三页互证，J336 勘误）");
     
    const Gender want = (gender_code == 1) ? Gender::MALE : Gender::FEMALE;
     
    const bool match = ctx->getPet(opp).gender == want;
    ctx->plugin_storage[k129AuditBase + owner] = match ? 2 : 1;
    if (match) {
        (void)j289_double_power_view(ctx, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_168_sleep_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 168, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 168, args,
                     "168 布局=[owner,target]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 168, args,
                     "需要 owner/target ∈ {0,1}");
    const bool sleeping = g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, static_cast<int>(AbnormalStatusId::Sleep));
    ctx->plugin_storage[k168AuditBase + owner] = sleeping ? 2 : 1;
    if (sleeping) {
        (void)j289_double_power_view(ctx, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(129, effect_129_foe_gender_double)
SKILL_EFFECT(168, effect_168_sleep_double)
