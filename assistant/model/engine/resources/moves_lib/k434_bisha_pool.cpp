 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1325AuditBase = 1013250000;    
constexpr int k1748AuditBase = 1017480000;    

inline int key1325(int owner, int slot) { return k1325AuditBase + owner * 16 + slot; }
inline int key1748(int owner, int slot) { return k1748AuditBase + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
 
 
 
EffectResult effect_1325_no_drop_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1325, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1325, args,
                     "1325 布局=[owner,target]（0 参模板）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1325, args, "需要 owner/target ∈ {0,1}");

     
     
    int drops = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] < 0) {
            ++drops;
        }
    }
    set_storage_int_local(ctx, key1325(owner, 3), drops);
    if (drops > 0) {
        set_storage_int_local(ctx, key1325(owner, 0), 0);    
        set_storage_int_local(ctx, key1325(owner, 1), 0);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key1325(owner, 0), 1);
     
     
    ctx->crit_happened[owner] = true;
    set_storage_int_local(ctx, key1325(owner, 1), 1);
    set_storage_int_local(ctx, key1325(owner, 2),
                          storage_int_local(ctx, key1325(owner, 2), 0) + 1);
    return EffectResult::kOk;
}

 
 
 
 

 
 
EffectResult k434_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[self] = true;
    set_storage_int_local(ctx, key1748(self, 4),
                          storage_int_local(ctx, key1748(self, 4), 0) + 1);
    return EffectResult::kOk;
}

EffectResult effect_1748_no_crit_must_crit_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1748, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1748, args,
                     "1748 布局=[owner,opp,rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1748, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1748, args, "需要 回合数 > 0");

    set_storage_int_local(ctx, key1748(owner, 0), rounds);
     
     
    const int crit = ctx->crit_happened[owner] ? 1 : 0;
    set_storage_int_local(ctx, key1748(owner, 1), crit);
    if (crit) {
        set_storage_int_local(ctx, key1748(owner, 2), 0);    
        set_storage_int_local(ctx, key1748(owner, 5), 1);
        return EffectResult::kOk;
    }
     
    const int start = register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner,
                                                  1748, rounds, {owner, 1 - owner},
                                                  &k434_must_crit_tick);
    set_storage_int_local(ctx, key1748(owner, 2), start);
    set_storage_int_local(ctx, key1748(owner, 5), 0);
    set_storage_int_local(ctx, key1748(owner, 3),
                          storage_int_local(ctx, key1748(owner, 3), 0) + 1);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1325, effect_1325_no_drop_must_crit)
SKILL_EFFECT(1748, effect_1748_no_crit_must_crit_window)
