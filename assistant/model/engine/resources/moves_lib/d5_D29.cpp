 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

constexpr int k1240ChargesKeyBase  = 990124010;   
constexpr int k1240ArmRoundKeyBase = 990124020;   
constexpr int k1240RiderArmedKeyBase = 990124030;  

int storage_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
EffectResult effect_1240_rider_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1240, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1240, args,
                     "1240 骑乘布局=[owner,denom]（int_count>=2）");
    const int owner = args.int_args[0];
    const int denom = args.int_args[1];
    if (owner < 0 || owner > 1 || denom <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int charges = storage_int(ctx, k1240ChargesKeyBase + owner);
    if (charges <= 0) {
        return EffectResult::kOk;    
    }
    if (ctx->roundCount <= storage_int(ctx, k1240ArmRoundKeyBase + owner)) {
        return EffectResult::kOk;    
    }
    const int target = 1 - owner;
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = max_hp_of(ctx, owner) / denom;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    ctx->plugin_storage[k1240ChargesKeyBase + owner] = charges - 1;
    return EffectResult::kOk;
}

 
EffectResult effect_1240_arm_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1240, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1240, args,
                     "1240 武装布局=[owner,target,count,denom]（int_count>=4）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k1240ChargesKeyBase + owner] = count;    
    ctx->plugin_storage[k1240ArmRoundKeyBase + owner] = ctx->roundCount;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
void register_1240_rider(BattleContext* ctx, State trigger, int owner, int denom, EffectFn fn) {
    Effect e(1240, 0, owner,  999, EffectArgs(std::vector<int>{owner, denom}), fn);
    auto ce = std::make_unique<ContinuousEffect>(
        e, trigger, owner,  999,
        ctx->round_effect_start_round(owner, 999, EffectWindowKind::InRounds));
    ce->source_id_ = 0;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

 
EffectResult effect_1240_not_defeat_charge(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1240, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1240, args,
                     "1240 布局=[owner,target,count,denom]（int_count>=4）");
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || count <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
     
     
    auto& memo = ctx->getPet(owner).on_stage_storage;
    const int epoch = ctx->round_effect_valid_id[owner];
    auto& registered = memo[k1240RiderArmedKeyBase];
    if (!registered.has_value() || any_int_or(registered) != epoch) {
        registered = epoch;
        ctx->plugin_storage[k1240ChargesKeyBase + owner] = 0;
        for (State st : {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT})
            register_1240_rider(ctx, st, owner, denom, &effect_1240_rider_tick);
    }
    const auto st = State::BATTLE_OPPONENT_DEFEAT_STATUS;
    Effect e(1240, 0, owner, 1, EffectArgs(std::vector<int>{owner, args.int_args[1], count, denom}),
             &effect_1240_arm_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, st, owner, 1, ctx->roundCount);
    ce->source_id_ = 1240;
    ctx->register_skill_effect(st, owner, std::move(ce));
    return EffectResult::kOk;
}

 
EffectResult effect_1241_flat_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1241, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1241, args,
                     "1241 布局=[owner,target,amount,denom]（int_count>=4）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0 || denom <= 0
        || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    int drain = amount;
    if (ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner)) {
        drain *= 2;    
    }
    (void)absorb_hp::take(ctx, owner, target, drain, DamageKind::FIXED);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1240, effect_1240_not_defeat_charge);
SKILL_EFFECT(1241, effect_1241_flat_drain);
