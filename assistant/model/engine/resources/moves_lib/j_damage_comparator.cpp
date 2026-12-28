 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <functional>

namespace {

constexpr int k632AuditBase = 996320100;
constexpr int k633AuditBase = 996330100;
constexpr int k639AuditBase = 996390100;
constexpr int k639TickAuditBase = 996390102;
constexpr int k632GuardBase = 996320200;
constexpr int k633GuardBase = 996330200;
constexpr int k639GuardBase = 996390200;

 
bool j255_cmp_pass(int cmp, int value, int threshold) {
    return cmp == 0 ? value > threshold : value < threshold;
}

int j255_storage_int(BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? fallback : any_int_or(it->second, fallback);
}

 
EffectResult j255_632_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner >= 0 && owner <= 1) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult j255_639_fixed_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int fixed = args.int_args[2];
    const int arm_round = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || fixed <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount <= arm_round) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, target, fixed);
    ctx->plugin_storage[k639TickAuditBase + owner] =
        j255_storage_int(ctx, k639TickAuditBase + owner, 0) + 1;
    return EffectResult::kOk;
}

 
void j255_arm_detect(BattleContext* ctx, int owner, int target, int guard_base,
                     int cmp, int threshold,
                     std::function<void(BattleContext*, int)> on_pass) {
    if (!ctx || !g_core || !on_pass) {
        return;
    }
    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[guard_base + owner] = token;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, guard_base, cmp, threshold, token, on_pass](BattleContext* c,
                                                                     int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (j255_storage_int(c, guard_base + owner) != token) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target) {
                return;
            }
            if (!d.isRed || d.final <= 0) {
                return;    
            }
            if (!j255_cmp_pass(cmp, d.final, threshold)) {
                return;
            }
            c->plugin_storage[guard_base + owner] = -1;    
            on_pass(c, d.final);
        });
}

 
 
EffectResult effect_632_damage_cmp_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 632, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 632, args,
                     "632 布局=[owner,target,方向,阈值,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int cmp = args.int_args[2];
    const int threshold = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     632, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(cmp == 0 || cmp == 1, 632, args, "方向码只能是 0(高于)/1(低于)");
    EFFECT_ARG_GUARD(threshold >= 0 && rounds > 0, 632, args, "需要 阈值>=0 且 回合>0");
    j255_arm_detect(ctx, owner, target, k632GuardBase, cmp, threshold,
                    [owner, target, rounds](BattleContext* c, int final_damage) {
                        c->plugin_storage[k632AuditBase + owner] = final_damage;
                        register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner, 632,
                                                    rounds, {owner, target},
                                                    &j255_632_must_crit_tick);
                    });
    return EffectResult::kOk;
}

 
 
EffectResult effect_633_damage_cmp_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 633, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 633, args,
                     "633 布局=[owner,target,方向,阈值,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int cmp = args.int_args[2];
    const int threshold = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     633, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(cmp == 0 || cmp == 1, 633, args, "方向码只能是 0(低于)/1(高于)");
    EFFECT_ARG_GUARD(threshold >= 0, 633, args, "需要 阈值 >= 0");
     
     
    j255_arm_detect(ctx, owner, target, k633GuardBase, 1 - cmp, threshold,
                    [owner, pct](BattleContext* c, int final_damage) {
                        c->plugin_storage[k633AuditBase + owner] = final_damage;
                        if (pct != 0 && g_core && g_core->heal_amount) {    
                            (void)g_core->heal_amount(c, owner, final_damage * pct / 100);
                        }
                    });
    return EffectResult::kOk;
}

 
 
EffectResult effect_639_damage_cmp_fixed_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 639, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 639, args,
                     "639 布局=[owner,target,方向,阈值,回合,固伤]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int cmp = args.int_args[2];
    const int threshold = args.int_args[3];
    const int rounds = args.int_args[4];
    const int fixed = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     639, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(cmp == 0 || cmp == 1, 639, args, "方向码只能是 0(高于)/1(低于)");
    EFFECT_ARG_GUARD(threshold >= 0 && rounds > 0, 639, args, "需要 阈值>=0 且 回合>0");
    EFFECT_ARG_GUARD(fixed > 0, 639, args, "需要 固伤 > 0");
    const int arm_round = ctx->roundCount;
    j255_arm_detect(ctx, owner, target, k639GuardBase, cmp, threshold,
                    [owner, target, rounds, fixed, arm_round](BattleContext* c,
                                                              int final_damage) {
                        c->plugin_storage[k639AuditBase + owner] = final_damage;
                         
                        for (const State st : {State::BATTLE_FIRST_AFTER_ACTION,
                                               State::BATTLE_SECOND_AFTER_ACTION}) {
                            register_next_rounds_effect(c, st, owner, 639, rounds,
                                                        {owner, target, fixed, arm_round},
                                                        &j255_639_fixed_tick);
                        }
                    });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(632, effect_632_damage_cmp_must_crit)
SKILL_EFFECT(633, effect_633_damage_cmp_heal)
SKILL_EFFECT(639, effect_639_damage_cmp_fixed_window)
