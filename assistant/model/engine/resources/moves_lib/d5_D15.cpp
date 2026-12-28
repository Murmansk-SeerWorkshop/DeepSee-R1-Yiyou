 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_3d4684ff_shields.h"
#include "../absorb.h"

namespace {

constexpr int k795UsesKeyBase = 990179510;    
constexpr int k795WatchArmBase = 990179520;   

 
 
 
 
 
 
 
 
 
EffectResult effect_795_ramp_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 795, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 795, args,
                     "795 布局=[owner,视角占位,step,cap]（int_count>=4）");
    const int owner = args.int_args[0];
    const int step = args.int_args[2];
    const int cap = args.int_args[3];
    if (owner < 0 || owner > 1 || step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    const int key = k795UsesKeyBase + owner;
     
     
    const int arm_key = k795WatchArmBase + owner;
    if (!ctx->plugin_storage.count(arm_key)) {
        ctx->plugin_storage[arm_key] = 1;
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,
             0,  false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor != owner) {
                    return;
                }
                wctx->plugin_storage.erase(k795UsesKeyBase + owner);
            },
            WatcherScope::TEAM);
    }
    const auto it = ctx->plugin_storage.find(key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[key] = uses;
    return effect_set_damage_amp_extra(ctx, EffectArgs(std::vector<int>{
        owner, 1 - owner, std::min(uses * step, cap)}));
}

 
EffectResult effect_1327_drain_shield_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_pink_damage
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || threshold <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->ws.resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
    const int drain = max_hp_of(ctx, target) / denom;
    if (drain <= 0) {
        return EffectResult::kOk;
    }
    (void)absorb_hp::take(ctx, owner, target, drain, DamageKind::PERCENT_VALUE);
    self_shield::renew(ctx->getPet(owner).shield_bank_, 1327, drain);
    return EffectResult::kOk;
}

 
EffectResult effect_1327_low_damage_drain_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || threshold <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 1327, 1,
                              {owner, target, threshold, denom},
                              &effect_1327_drain_shield_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(795, effect_795_ramp_amp);
SKILL_EFFECT(1327, effect_1327_low_damage_drain_shield);
