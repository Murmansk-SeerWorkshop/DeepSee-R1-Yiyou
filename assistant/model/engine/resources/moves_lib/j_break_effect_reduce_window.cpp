 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

constexpr int kBreakBase = 991886000;    
constexpr int kPctBase = 991886100;      

 
EffectResult j274_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    if (owner < 0 || owner > 1 || pct < 0) {
        return EffectResult::kOk;
    }
    int(&slots)[4] = ctx->ws.damage_reduce_mul[owner];    
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1886_break_effect_reduce_window(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1886, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1886, args,
                     "1886 布局=[owner,target,回合,下回合数,减伤%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int next_rounds = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1886, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && next_rounds > 0, 1886, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 1886, args, "减伤率须在 [0,100]");

    ctx->plugin_storage[kBreakBase + self] = 0;
    ctx->plugin_storage[kPctBase + self] = pct;
     
    limited_skill::during(ctx, self, 1886, EventType::EVENT_BREAK, rounds,
        [self, next_rounds, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            const int prev = any_int_or(c->plugin_storage[kBreakBase + self]);
            c->plugin_storage[kBreakBase + self] = prev + 1;
            c->plugin_storage[kPctBase + self] = pct;
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, 1 - self, 1886,
                                        next_rounds, {self, pct}, &j274_reduce_tick);
        },
         false);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1886, effect_1886_break_effect_reduce_window)
