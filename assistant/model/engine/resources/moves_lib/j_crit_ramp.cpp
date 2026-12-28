 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kJ146CounterBase = 990441000;    
constexpr int kJ146AuditBase   = 990441100;    

 
EffectResult j146_441_move_right_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int step = args.int_args[1];
    const int cap = args.int_args[2];
    if (self < 0 || self > 1 || step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    const long long n = any_int_or(ctx->plugin_storage[kJ146CounterBase + self]);
    const int declared = static_cast<int>(std::min<long long>(n * step, cap));
    ctx->ws.crit_rate_add[self] += static_cast<float>(declared);
    ctx->plugin_storage[kJ146AuditBase + self] = declared * 100;    
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_441_crit_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 441, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 441, args,
                     "441 布局=[owner,target,步长,上限]");
    const int self = args.int_args[0];
    const int step = args.int_args[2];
    const int cap = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     441, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(step > 0 && cap > 0, 441, args, "需要 步长/上限 > 0");
     
    const int key = kJ146CounterBase + self;
    ctx->plugin_storage[key] = any_int_or(ctx->plugin_storage[key]) + 1;
     
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 441,
                                 1, {self, step, cap}, &j146_441_move_right_tick);
    return EffectResult::kOk;
}

SKILL_EFFECT(441, effect_441_crit_ramp)
