 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1750SaveBase = 991750000;    
constexpr int k1750MaskBase = 991750100;    
constexpr int k1750AuditBase = 991750200;   
constexpr int k1874SaveBase = 991874000;
constexpr int k1874MaskBase = 991874100;
constexpr int k1874AuditBase = 991874200;

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
int storage_int(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
EffectResult restore_impl(BattleContext* ctx, const EffectArgs& args, int save_base,
                          int mask_base) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    const int mask = storage_int(ctx, mask_base + owner, 0);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (mask & (1 << i)) {
            ctx->ws.view_levels[owner][i] = storage_int(ctx, save_base + owner * 8 + i, 0);
        }
    }
    set_storage_int(ctx, mask_base + owner, 0);
    return EffectResult::kOk;
}

EffectResult effect_1750_restore(BattleContext* ctx, const EffectArgs& args) {
    return restore_impl(ctx, args, k1750SaveBase, k1750MaskBase);
}

EffectResult effect_1874_restore(BattleContext* ctx, const EffectArgs& args) {
    return restore_impl(ctx, args, k1874SaveBase, k1874MaskBase);
}

 
EffectResult rewrite_impl(BattleContext* ctx, const EffectArgs& args, int effect_id,
                          int save_base, int mask_base, int audit_base, bool mirror,
                          EffectFn restore_fn) {
    EFFECT_ARG_GUARD(ctx != nullptr, effect_id, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 1, effect_id, args,
                     "0 参效果布局=[owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, effect_id, args, "owner 越界");

    int mask = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = ctx->ws.view_levels[owner][i];
        if (level >= 0) {
            continue;    
        }
        set_storage_int(ctx, save_base + owner * 8 + i, level);
        ctx->ws.view_levels[owner][i] = mirror ? -level : 0;
        mask |= (1 << i);
    }
    set_storage_int(ctx, audit_base + owner, mask);
    if (mask == 0) {
        return EffectResult::kOk;    
    }

    set_storage_int(ctx, mask_base + owner, mask);
     
     
    const std::vector<int> payload{owner};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, owner, 1, EffectArgs(payload), restore_fn);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1750_ignore_own_drops(BattleContext* ctx, const EffectArgs& args) {
    return rewrite_impl(ctx, args, 1750, k1750SaveBase, k1750MaskBase, k1750AuditBase,
                         false, &effect_1750_restore);
}

 
EffectResult effect_1874_drops_as_boosts(BattleContext* ctx, const EffectArgs& args) {
    return rewrite_impl(ctx, args, 1874, k1874SaveBase, k1874MaskBase, k1874AuditBase,
                         true, &effect_1874_restore);
}

}   

SKILL_EFFECT(1750, effect_1750_ignore_own_drops)
SKILL_EFFECT(1874, effect_1874_drops_as_boosts)
