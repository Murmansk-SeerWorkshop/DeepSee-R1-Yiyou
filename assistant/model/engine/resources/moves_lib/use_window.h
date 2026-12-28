#pragma once
#include "common.h"

 
 
 
inline void register_window_from_now(BattleContext* ctx, State state, int owner, int id,
                                     int rounds, std::vector<int> payload, EffectFn tick) {
    Effect e(id, 0, owner, rounds, EffectArgs(std::move(payload)), tick);
    auto entry = std::make_unique<ContinuousEffect>(e, state, owner, rounds, ctx->roundCount);
    entry->source_id_ = id;
    ctx->register_skill_effect(state, owner, std::move(entry));
}

 
template<EffectFn Tick>
inline void register_cast_window(BattleContext* ctx, State state, int owner, int id,
                                 int rounds, std::vector<int> payload) {
    register_window_from_now(ctx, state, owner, id, rounds, std::move(payload), Tick);
}

 
 
template<EffectFn Tick>
inline void register_use_window(BattleContext* ctx, State state, int owner, int id,
                                int rounds, std::vector<int> payload) {
    payload.push_back(ctx->round_effect_start_round(owner, rounds));
    register_round_effect(ctx, state, owner, id, rounds, std::move(payload),
        [](BattleContext* c, const EffectArgs& args) {
            if (c->roundCount < args.int_args[args.int_count - 1]) return EffectResult::kOk;
            return Tick(c, args);
        });
}
