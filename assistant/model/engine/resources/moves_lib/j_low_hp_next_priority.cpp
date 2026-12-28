 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
constexpr int chargeKey = 1230;
EffectResult j226_1230_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    auto& m = ctx->getPet(self).on_stage_storage;
    if (used_skill_this_round(ctx, self) && any_int_or(m[chargeKey]) > 0)
        ctx->ws.preemptive_level[self] += bonus;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1230_low_hp_next_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1230, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1230, args,
                     "1230 布局=[owner,target,times,bonus]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1230,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (ctx->getPet(owner).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;
    }
     
    if (times > 0 && bonus > 0) {
        auto& remaining = ctx->getPet(owner).on_stage_storage[chargeKey];
        remaining = times;
        const auto st = State::BATTLE_FIRST_MOVE_RIGHT;
        Effect effect(1230, 0, owner, -1, EffectArgs(std::vector<int>{owner, opp, bonus}),
                      &j226_1230_priority_tick);
        auto ce = std::make_unique<ContinuousEffect>(effect, st, owner, -1, ctx->roundCount);
        ce->source_id_ = 1230;
        ctx->register_skill_effect(st, owner, std::move(ce));
        limited_skill::watch(ctx, owner, 1230, EventType::EVENT_SKILL_USED, WatcherScope::ON_STAGE, 0,
            [owner, start=ctx->roundCount](BattleContext* c, const BattleEvent& ev) {
                if (ev.actor != owner || c->roundCount <= start) return false;
                auto& charges = c->getPet(owner).on_stage_storage[chargeKey];
                int left = any_int_or(charges) - 1;
                charges = left;
                return left <= 0;
            });
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1230, effect_1230_low_hp_next_priority)
