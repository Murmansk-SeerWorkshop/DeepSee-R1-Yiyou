 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/numerical-properties.h>

namespace {

 
 
EffectResult j153_1708_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[0];
    const int down = args.int_args[1];
    if (opp < 0 || opp > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[opp] -= down;
    return EffectResult::kOk;
}

 
constexpr int kLastHurt1708 = 17080001;
void arm_1708(BattleContext* ctx, int owner, int, int id) {
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
        0, false, [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.target == owner && ev.amount > 0)
                c->getPet(owner).on_stage_storage[kLastHurt1708] = c->roundCount;
        }, WatcherScope::TEAM, 0, id, BattleCallbackCopy::Audited);
}

 
EffectResult effect_1708_untouched_preempt_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1708, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1708, args,
                     "1708 布局=[owner,target,rounds,down]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1708,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0, 1708, args,
                     "需要 回合/降级 > 0");
    const auto& history = ctx->getPet(self).on_stage_storage;
    const auto hurt = history.find(kLastHurt1708);
    if (ctx->ws.round_taken_attack_damage[self] > 0 ||
        (hurt != history.end() && any_int_or(hurt->second) == ctx->roundCount))
        return EffectResult::kOk;
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 1708,
                                args.int_args[2], {opp, args.int_args[3]}, &j153_1708_tick);
    return EffectResult::kOk;
}

}   

CARRY_EFFECT(1708, arm_1708)
SKILL_EFFECT(1708, effect_1708_untouched_preempt_down);
