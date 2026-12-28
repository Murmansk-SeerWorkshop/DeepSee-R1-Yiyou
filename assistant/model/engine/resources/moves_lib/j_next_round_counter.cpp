#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <memory>

#include "common.h"
#include "limited_skill.h"

namespace {

 
int j84_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j84_560_attack_fixed_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->fixed_damage || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int fixed = a.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || fixed <= 0) {
        return EffectResult::kOk;
    }
     
    if (j84_bucket_acting_side(c) != self || !executed_skill_this_round(c, self)
        || !executed_skill_is_attack(c, self)) {
        return EffectResult::kOk;
    }
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(c, opp, fixed);
    return EffectResult::kOk;
}

 
 
 
EffectResult j84_560_arm_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (j84_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    const std::vector<int> payload{self, 1 - self, a.int_args[2]};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(c, st, self, 560,  1, payload,
                                    &j84_560_attack_fixed_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_560_next_attack_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 560, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 560, args,
                     "560 布局=[owner,target,固伤]");
    const int self = args.int_args[0];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 560, args, "owner 越界");
    EFFECT_ARG_GUARD(fixed > 0, 560, args, "需要 固伤 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(560, 0, self, -1, EffectArgs({self, 1 - self, fixed}),
                     &j84_560_arm_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 560;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
constexpr int k715ArmBase = 990715000;    

EffectResult j84_715_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    const int drop = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp || slots <= 0
        || drop == 0) {
        return EffectResult::kOk;
    }
    const int drop_abs = drop < 0 ? -drop : drop;    
    const int arm_rc = ctx->roundCount;
    ctx->plugin_storage[k715ArmBase + owner] = 1;
    for (const EventType type : limited_skill::kAttackedEvents) ctx->event_center_.register_watcher(
        type, owner, ctx->roundCount,  2,
         false,
        [owner, opp, slots, drop_abs, arm_rc](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->stat_drop) {
                return;
            }
            const int key = k715ArmBase + owner;
            const auto it = c->plugin_storage.find(key);
            if (it == c->plugin_storage.end() || any_int_or(it->second) != 1) {
                return;    
            }
            if (c->roundCount <= arm_rc) {
                return;    
            }
            if (!limited_skill::attacked(c, ev, owner, 715)) {
                return;
            }
            c->plugin_storage.erase(it);
             
            int pool[BattleContext::kAbilityLevelSlotCount] = {0, 1, 2, 3, 4, 5};
            const int n = BattleContext::kAbilityLevelSlotCount;
            for (int i = n - 1; i > 0; --i) {
                std::swap(pool[i], pool[choose_skill_range(*c, 715, 0, owner, opp, 0, i)]);
            }
            for (int k = 0; k < slots && k < n; ++k) {
                (void)g_core->stat_drop(c, opp, pool[k], drop_abs, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult effect_715_hit_counter_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 715, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 715, args,
                     "715 布局=[owner,target,项数,降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    const int drop = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     715, args, "需要 owner/target ∈ {0,1}");
     
     
    EFFECT_ARG_GUARD(slots > 0 && drop != 0, 715, args, "需要 项数 > 0 且 降幅 ≠ 0");
    return j84_715_arm(ctx, args);
}

}   

SKILL_EFFECT(560, effect_560_next_attack_fixed)
SKILL_EFFECT(715, effect_715_hit_counter_drop)
