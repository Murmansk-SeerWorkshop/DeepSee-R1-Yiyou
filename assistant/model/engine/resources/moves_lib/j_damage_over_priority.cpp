 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <functional>

namespace {

constexpr int k591AuditBase = 991591100;    
constexpr int k591GrantBase = 991591101;    
constexpr int k591GuardBase = 991591200;    

int j311_storage_int(const BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return fallback;
    }
    return any_int_or(it->second, fallback);
}

 
EffectResult j591_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
 
 
 
void j311_arm_detect(BattleContext* ctx, int owner, int target, int guard_base, int threshold,
                     std::function<void(BattleContext*, int)> on_pass) {
    if (!ctx || !on_pass) {
        return;
    }
    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[guard_base + owner] = token;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, guard_base, threshold, token, on_pass](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (j311_storage_int(c, guard_base + owner) != token) {
                return;    
            }
            if (c->skill_use_seq[owner] != token) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target) {
                return;
            }
            if (!d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final <= threshold) {
                return;    
            }
            c->plugin_storage[guard_base + owner] = -1;    
            on_pass(c, d.final);
        });
}

 
 
EffectResult effect_591_damage_over_next_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 591, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 591, args,
                     "591 布局=[owner,target,阈值,回合,先制]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int rounds = args.int_args[3];
    const int bonus = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     591, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0 && rounds >= 0, 591, args, "需要 阈值>=0 且 回合>=0");
    j311_arm_detect(ctx, owner, target, k591GuardBase, threshold,
                    [owner, rounds, bonus](BattleContext* c, int final_damage) {
        c->plugin_storage[k591AuditBase + owner] = final_damage;
        c->plugin_storage[k591GrantBase + owner] = rounds;
         
        register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, owner, 591, rounds,
                                    {owner, bonus}, &j591_priority_tick);
    });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(591, effect_591_damage_over_next_priority)
