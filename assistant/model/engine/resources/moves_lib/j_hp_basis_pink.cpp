 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdint>

namespace {

constexpr int k1229PinkAuditBase = 991229000;   
constexpr int k673PinkAuditBase = 996730000;    
constexpr int k673LostAuditBase = 996730100;    
constexpr int k1045PinkAuditBase = 991045000;   

 
 
EffectResult effect_1229_hp_advantage_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1229, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1229, args,
                     "1229 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1229, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1229, args, "需要 分母 > 0");
    ctx->plugin_storage[k1229PinkAuditBase + owner] = 0;
    const int self_hp = ctx->getPet(owner).hp;
    const int foe_hp = ctx->getPet(target).hp;
    if (self_hp <= foe_hp) {
        return EffectResult::kOk;    
    }
    const int pink = self_hp / denom;
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1229PinkAuditBase + owner] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_673_lost_hp_pct_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 673, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 673, args,
                     "673 布局=[owner,target,状态码,百分比]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     673, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(status >= 0, 673, args, "需要 状态码 >= 0");
    EFFECT_ARG_GUARD(pct >= 0, 673, args, "需要 百分比 >= 0");
    ctx->plugin_storage[k673PinkAuditBase + owner] = 0;
    const int max_hp = max_hp_of(ctx, target);
    const int lost = std::max(0, max_hp - ctx->getPet(target).hp);
    ctx->plugin_storage[k673LostAuditBase + owner] = lost;
    const bool statused = g_core && g_core->has_active_anomaly
                          && g_core->has_active_anomaly(ctx, target, status);
    if (statused) {
        return EffectResult::kOk;    
    }
     
    const int pink = static_cast<int>(static_cast<std::int64_t>(lost) * pct / 100);
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k673PinkAuditBase + owner] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult j290_1045_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int pink = max_hp_of(ctx, owner) / denom;
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1045PinkAuditBase + owner] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1045_notdefeat_max_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1045, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1045, args,
                     "1045 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1045, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1045, args, "需要 分母 > 0");
    ctx->plugin_storage[k1045PinkAuditBase + owner] = 0;
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 1045,  1, {owner, target, denom},
                              &j290_1045_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1229, effect_1229_hp_advantage_pink)
SKILL_EFFECT(673, effect_673_lost_hp_pct_pink)
SKILL_EFFECT(1045, effect_1045_notdefeat_max_pink)
