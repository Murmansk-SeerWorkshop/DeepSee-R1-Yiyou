 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <functional>
#include <vector>

namespace {

 
constexpr int k1966ClearAudit   = 1019660001;
constexpr int k1966AtkAudit     = 1019660002;
constexpr int k1966PinkAudit    = 1019660003;
constexpr int k1966PinkApplied  = 1019660004;
constexpr int k1967Audit        = 1019670001;
constexpr int k1968ModeAudit    = 1019680001;
constexpr int k1968ExpiryAudit  = 1019680002;
constexpr int k1969Audit        = 1019690001;
constexpr int k1970ModeAudit    = 1019700001;
constexpr int k1970ExpiryAudit  = 1019700002;
constexpr int k1971ReleaseAudit = 1019710001;
constexpr int k1971LockAudit    = 1019710002;
constexpr int k1971NullifyAudit = 1019710003;    

 
constexpr int kHuiTiBase = 4695000;    
constexpr int kShiTiBase = 4695010;    

 
 
bool k417_is_first_mover(const BattleContext* ctx, int self) {
    if (!ctx || self < 0 || self > 1) {
        return false;
    }
    switch (ctx->preemptive_right) {
        case PreemptiveRight::SEER_ROBOT_1: return self == 0;
        case PreemptiveRight::SEER_ROBOT_2: return self == 1;
        default: return false;
    }
}

 
int k417_marker_expiry(const BattleContext* ctx, int base, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(base + side);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
bool k417_marker_held(const BattleContext* ctx, int base, int side) {
    if (!ctx) {
        return false;
    }
    const int expiry = k417_marker_expiry(ctx, base, side);
    return expiry > 0 && expiry >= ctx->roundCount;
}

 
int k417_marker_attach_or_refresh(BattleContext* ctx, int base, int side,
                                  int attach_rounds, int refresh_rounds) {
    const int now = ctx->roundCount;
    const bool held = k417_marker_held(ctx, base, side);
    const int expiry = now + (held ? refresh_rounds : attach_rounds) - 1;
    ctx->plugin_storage[base + side] = expiry;
    return held ? 2 : 1;
}

 
bool k417_marker_release(BattleContext* ctx, int base, int side) {
    if (!k417_marker_held(ctx, base, side)) {
        return false;
    }
    ctx->plugin_storage.erase(base + side);
    return true;
}

 
EffectResult effect_1966_clear_marker_damage_window(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1966, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1966, args,
                     "1966 布局=[owner,target,攻击增伤%,固伤百分比增伤%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int atk_pct = args.int_args[2];
    const int pink_pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1966, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(atk_pct > 0 && pink_pct > 0, 1966, args, "需要 两档增伤%>0");
     
    int cleared = 0;
    if (g_core && g_core->clear_stat_boosts) {
        cleared = g_core->clear_stat_boosts(ctx, target);
    }
    ctx->plugin_storage[k1966ClearAudit] = cleared;
    if (cleared <= 0) {
        return EffectResult::kOk;    
    }
     
    const int start =
        ctx->round_effect_start_round(owner, 1, EffectWindowKind::NextRounds);
    if (k417_marker_held(ctx, kHuiTiBase, owner)) {
         
         
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1966, 1,
                                    {owner, target, atk_pct}, &effect_set_damage_amp);
        ctx->plugin_storage[k1966AtkAudit] = atk_pct;
    }
    if (k417_marker_held(ctx, kShiTiBase, target)) {
         
        const int expire = start + 1;
         
        const int bound_epoch = ctx->round_effect_valid_id[owner];
        ctx->rule_center_.grant_carrier(owner, 1966, 1, start, EffectScope::ON_STAGE, bound_epoch);
        ctx->register_pink_damage_effect(
            PinkDamagePhase::AMP, owner,
            [owner, bound_epoch, pink_pct, start, expire](BattleContext* c, int bucket_owner) {
                if (!c || c->round_effect_valid_id[owner] != bound_epoch || bucket_owner != owner) {
                    return;
                }
                PinkDamageResolved& p = c->resolvedPink;
                if (p.actor != owner || p.final <= 0) {
                    return;
                }
                if (c->roundCount < start || c->roundCount >= expire) {
                    return;
                }
                const int added = p.final * pink_pct / 100;
                if (added <= 0) {
                    return;
                }
                p.final += added;
                c->plugin_storage[k1966PinkApplied] = added;
            });
        ctx->plugin_storage[k1966PinkAudit] = pink_pct;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1967_huiti_break_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1967, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1967, args,
                     "1967 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0, 1967, args,
                     "需要 owner∈{0,1} 且 回合>0");
    if (!k417_marker_held(ctx, kHuiTiBase, owner)) {
        return EffectResult::kOk;    
    }
    const int extra = k417_is_first_mover(ctx, owner) ? 0 : 1;    
    ctx->grant_immunity(owner, ImmunityType::BREAK, coverage_all(),  0,
                         rounds + extra,  1967,
                         false, EffectScope::ON_STAGE,
                         0,  1967);
    ctx->plugin_storage[k1967Audit] = rounds + extra;
    return EffectResult::kOk;
}

 
EffectResult effect_1968_shiti_attach_refresh(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1968, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1968, args,
                     "1968 布局=[owner,target,附加回合,刷新回合]");
    const int target = args.int_args[1];
    const int attach_rounds = args.int_args[2];
    const int refresh_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(target >= 0 && target <= 1 && attach_rounds > 0 && refresh_rounds > 0,
                     1968, args, "需要 target∈{0,1} 且 两档回合>0");
    const int mode = k417_marker_attach_or_refresh(ctx, kShiTiBase, target,
                                                   attach_rounds, refresh_rounds);
    ctx->plugin_storage[k1968ModeAudit] = mode;
    ctx->plugin_storage[k1968ExpiryAudit] =
        k417_marker_expiry(ctx, kShiTiBase, target);
    return EffectResult::kOk;
}

 
EffectResult effect_1969_shiti_boost_protect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1969, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1969, args,
                     "1969 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0, 1969, args,
                     "需要 owner∈{0,1} 且 回合>0");
    if (!k417_marker_held(ctx, kShiTiBase, 1 - owner)) {
        return EffectResult::kOk;    
    }
    const int extra = k417_is_first_mover(ctx, owner) ? 0 : 1;    
     
    ctx->grant_immunity(owner, ImmunityType::STAT_CLEAR, coverage_all(),  0,
                         rounds + extra,  1969,
                         false, EffectScope::ON_STAGE,
                         0,  1969);
    ctx->grant_immunity(owner, ImmunityType::STAT_BOOST, coverage_all(),  0,
                         rounds + extra,  1969,
                         false, EffectScope::ON_STAGE,
                         0,  1969);
    ctx->plugin_storage[k1969Audit] = rounds + extra;
    return EffectResult::kOk;
}

 
EffectResult effect_1970_huiti_attach_refresh(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1970, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1970, args,
                     "1970 布局=[owner,target,附加回合,刷新回合]");
    const int owner = args.int_args[0];
    const int attach_rounds = args.int_args[2];
    const int refresh_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && attach_rounds > 0 && refresh_rounds > 0,
                     1970, args, "需要 owner∈{0,1} 且 两档回合>0");
    const int mode = k417_marker_attach_or_refresh(ctx, kHuiTiBase, owner,
                                                   attach_rounds, refresh_rounds);
    ctx->plugin_storage[k1970ModeAudit] = mode;
    ctx->plugin_storage[k1970ExpiryAudit] =
        k417_marker_expiry(ctx, kHuiTiBase, owner);
    return EffectResult::kOk;
}

 
 
EffectResult k417_1971_nullify_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.priority_nullified[target] = true;
    ctx->plugin_storage[k1971NullifyAudit] = ctx->roundCount;
    return EffectResult::kOk;
}

 
EffectResult k417_1971_deferred(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1971, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1971, args,
                     "1971 延迟节点布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1971, args, "需要 owner/target ∈ {0,1} 且不同侧");
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    int mask = 0;
    if (k417_marker_release(ctx, kHuiTiBase, owner)) {
        mask |= 1;    
    }
    if (k417_marker_release(ctx, kShiTiBase, target)) {
        mask |= 2;    
    }
    ctx->plugin_storage[k1971ReleaseAudit] = mask;
    if (mask == 0) {
        return EffectResult::kOk;    
    }
     
    const int lock_start =
        ctx->round_effect_start_round(owner, 1, EffectWindowKind::NextRounds);
    ctx->rule_center_.grant_switch_lock(owner,  1971, target,
                                         1, lock_start, EffectScope::ON_STAGE,
                                        ctx->round_effect_valid_id[owner]);
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1971, 1,
                                {target}, &k417_1971_nullify_tick);
    ctx->plugin_storage[k1971LockAudit] = 1;
    return EffectResult::kOk;
}

EffectResult effect_1971_release_lock_nullify(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1971, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1971, args,
                     "1971 布局=[owner,target]（零参载体，引擎注入双方）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1971, args, "需要 owner/target ∈ {0,1} 且不同侧");
     
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 1971, 1, {owner, target},
                              &k417_1971_deferred);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1966, effect_1966_clear_marker_damage_window)
SKILL_EFFECT(1967, effect_1967_huiti_break_immune)
SKILL_EFFECT(1968, effect_1968_shiti_attach_refresh)
SKILL_EFFECT(1969, effect_1969_shiti_boost_protect)
SKILL_EFFECT(1970, effect_1970_huiti_attach_refresh)
SKILL_EFFECT(1971, effect_1971_release_lock_nullify)
