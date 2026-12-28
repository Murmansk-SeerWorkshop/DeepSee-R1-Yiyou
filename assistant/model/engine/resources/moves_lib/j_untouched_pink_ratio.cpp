 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAudit1801 = 991801200;       
constexpr int kAudit1631 = 991631200;       

 
constexpr int kHit1801 = 18010001;
void arm_1801(BattleContext* ctx, int owner, int, int id) {
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
        0, false, [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.target == owner && ev.amount > 0 && ev.damage_kind == int(DamageKind::NORMAL))
                c->getPet(owner).soulmark_storage[kHit1801 + (c->roundCount & 1)] = c->roundCount;
        }, WatcherScope::TEAM, 0, id, BattleCallbackCopy::Audited);
}

 
 
EffectResult effect_1801_last_round_untouched_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1801, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1801, args,
                     "1801 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1801, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1801, args, "需要 分母 > 0");
    const int last_round = ctx->roundCount - 1;
    if (last_round < 0) {
        return EffectResult::kOk;    
    }
    const auto& history = ctx->getPet(owner).soulmark_storage;
    const auto hit = history.find(kHit1801 + (last_round & 1));
    if (hit != history.end() && any_int_or(hit->second) == last_round) {
        ctx->plugin_storage[kAudit1801 + owner] = 0;
        return EffectResult::kOk;    
    }
    const int pink = max_hp_of(ctx, target) / denom;
    if (pink <= 0 || ctx->getPet(target).hp <= 0) {
        ctx->plugin_storage[kAudit1801 + owner] = 0;
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kAudit1801 + owner] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult j263_1631_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target
        || denom <= 0) {
        return EffectResult::kOk;
    }
    const auto& history = ctx->getPet(owner).soulmark_storage;
    auto hit = history.find(kHit1801 + (ctx->roundCount & 1));
    if (hit != history.end() && any_int_or(hit->second) == ctx->roundCount) {
        ctx->plugin_storage[kAudit1631 + owner] = -1;
        return EffectResult::kOk;    
    }
    const int pink = max_hp_of(ctx, target) / denom;
    if (pink <= 0 || ctx->getPet(target).hp <= 0) {
        ctx->plugin_storage[kAudit1631 + owner] = -1;
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kAudit1631 + owner] = ctx->roundCount;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1631_window_untouched_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1631, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1631, args,
                     "1631 布局=[owner,target,回合,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1631, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 1631, args, "需要 回合/分母 > 0");
    ctx->plugin_storage[kAudit1631 + owner] = -1;
    register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_1, owner, 1631, rounds,
                          {owner, target, denom}, &j263_1631_round_end);
    return EffectResult::kOk;
}

}   

CARRY_EFFECT(1801, arm_1801)
CARRY_EFFECT(1631, arm_1801)
SKILL_EFFECT(1801, effect_1801_last_round_untouched_pink)
SKILL_EFFECT(1631, effect_1631_window_untouched_pink)
