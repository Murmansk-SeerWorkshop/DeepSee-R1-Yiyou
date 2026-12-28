 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <effects/pink_damage_pipeline.h>

#include "../leichen_runtime.h"

namespace {

 
constexpr int k2576AuditBase = 1025760000;
constexpr int k2576WinBase = 1025761000;     
constexpr int k2576ArmBase = 1025761100;     
constexpr int k2576CapLedger = 1025761200;   
constexpr int k2576AliveBase = 1025761300;   
constexpr int k2591AuditBase = 1025910000;   

void set_st(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

int get_st(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? def : any_int_or(it->second, def);
}

void bump_st(BattleContext* ctx, int key) {
    set_st(ctx, key, get_st(ctx, key, 0) + 1);
}

 
 
int audit_key_of(int base, int owner, int slot) {
    return base + owner * 32 + slot;
}

 
 
 
 
 

 
int leiyi_bucket_acting_side(const BattleContext* ctx) {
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

 
void leiyi_2576_install(BattleContext* ctx, int owner) {
     
     
    auto& st = ctx->getPet(owner).on_stage_storage;
    if (st.count(kLeiYiCapArmKey)) {
        return;    
    }
    st[kLeiYiCapArmKey] = 1;
    ctx->register_pink_damage_effect(
        PinkDamagePhase::CAP, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
             
             
             
             
             
             
             
            if (get_st(c, k2576AliveBase + owner, -1) < c->roundCount - 1) {
                return;    
            }
            if (c->roundCount > get_st(c, k2576WinBase + owner, -1)) {
                return;    
            }
             
             
            const int cap = get_st(c, k2576CapLedger + owner, -1);
            PinkDamageResolved& r = c->resolvedPink;
            if (cap <= 0 || r.target != owner || r.final <= 0) {
                return;
            }
            if (r.final > cap) {
                r.final = cap;
                bump_st(c, audit_key_of(k2576AuditBase, owner, 3));
            }
        });
     
     
     
     
     
     
    constexpr int k2576BreakArmBase = 1025761400;    
    if (!ctx->plugin_storage.count(k2576BreakArmBase + owner)) {
        ctx->plugin_storage.emplace(k2576BreakArmBase + owner, 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_BREAK, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner) {
                    return;
                }
                set_st(c, k2576AliveBase + owner, -1);
                bump_st(c, audit_key_of(k2576AuditBase, owner, 4));
            },
            WatcherScope::TEAM);
    }
}

 
 
 
EffectResult leiyi_2576_window_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    set_st(c, k2576AliveBase + owner, c->roundCount);
    return EffectResult::kOk;
}

 
EffectResult effect_2576_pink_cap_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2576, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2576, args,
                     "2576 布局=[owner,target,rounds,cap]（args_num=2）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int cap = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2576, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && cap > 0, 2576, args, "需要 rounds/cap > 0");
     
    const int start = ctx->round_effect_start_round(owner, rounds);
    const int win_end = start + rounds - 1;
    set_st(ctx, k2576WinBase + owner, win_end);
    set_st(ctx, k2576CapLedger + owner, cap);    
     
    set_st(ctx, k2576AliveBase + owner, ctx->roundCount);
    set_st(ctx, audit_key_of(k2576AuditBase, owner, 0), rounds);
    set_st(ctx, audit_key_of(k2576AuditBase, owner, 1), cap);
    set_st(ctx, audit_key_of(k2576AuditBase, owner, 2), win_end);
    leiyi_2576_install(ctx, owner);
     
     
    {
        Effect e(2576, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
                 &leiyi_2576_window_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_START, owner,
                                                      rounds, start);
        ce->source_id_ = 2576;
        ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    }
    bump_st(ctx, audit_key_of(k2576AuditBase, owner, 8));
    return EffectResult::kOk;
}

 
EffectResult leiyi_2591_boost_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int pct = a.int_args[1];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }

    c->ws.damage_add_pct[owner] += static_cast<float>(pct);
    bump_st(c, audit_key_of(k2591AuditBase, owner, 4));
    return EffectResult::kOk;
}

 
EffectResult leiyi_2591_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int me = a.int_args[0];
    const int pp = a.int_args[2];
    const int pct = a.int_args[3];
    if (me < 0 || me > 1 || leiyi_bucket_acting_side(c) != me) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - me;
    set_st(c, audit_key_of(k2591AuditBase, me, 8),
           get_st(c, audit_key_of(k2591AuditBase, me, 8), 0) + 1);
    if (opp < 0 || opp > 1 || c->getPet(opp).hp <= 0) {
        set_st(c, audit_key_of(k2591AuditBase, me, 9), 1);    
        return EffectResult::kOk;
    }
    bump_st(c, audit_key_of(k2591AuditBase, me, 5));
     
    int restored = 0;
    if (g_core && g_core->pp_restore) {
        restored = g_core->pp_restore(c, me, pp,  false);
    }
    set_st(c, audit_key_of(k2591AuditBase, me, 2), restored);
     
    const int start = register_next_rounds_effect(c, State::BATTLE_ROUND_START, me,
        2591, 1, {me, pct}, &leiyi_2591_boost_tick);
    set_st(c, audit_key_of(k2591AuditBase, me, 3), start);
    return EffectResult::kOk;
}

 
EffectResult effect_2591_undefeated_pp_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2591, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2591, args,
                     "2591 布局=[owner,target,pp,pct]（args_num=2）");
    const int owner = args.int_args[0];
    const int pp = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2591, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(pp > 0 && pct > 0, 2591, args, "需要 pp/pct > 0");
    set_st(ctx, audit_key_of(k2591AuditBase, owner, 0), pp);
    set_st(ctx, audit_key_of(k2591AuditBase, owner, 1), pct);
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2591, 0, owner, -1, EffectArgs(args.owned_int_args), &leiyi_2591_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2591;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_2570_invalid_break_fullheal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2570, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2570, args,
                     "2570 布局=[owner,target]（args_num=0 仍带双参）");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int target = 1 - owner;
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, target);
    }
    if (g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2576, effect_2576_pink_cap_window)
SKILL_EFFECT(2591, effect_2591_undefeated_pp_boost)
SKILL_EFFECT(2570, effect_2570_invalid_break_fullheal)
 
 
