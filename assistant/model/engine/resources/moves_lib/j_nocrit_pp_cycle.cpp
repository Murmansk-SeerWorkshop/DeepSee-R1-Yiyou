 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kCritAuditBase = 991689100;      
constexpr int kRestoreAuditBase = 991689200;   
constexpr int kReduceAuditBase = 991689300;    

 
int j300_bucket_acting_side(const BattleContext* ctx) {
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

void j300_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
EffectResult j300_1689_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int restore = args.int_args[2];
    const int reduce = args.int_args[3];
    if (j300_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;    
    }
    const bool crit = ctx->crit_happened[self];
    j300_set_storage(ctx, kCritAuditBase + self, crit ? 1 : 0);
    if (crit) {
        return EffectResult::kOk;    
    }
    int changed = 0;
    if (g_core && g_core->pp_restore) {
        changed = g_core->pp_restore(ctx, self, restore,  false);
    }
    j300_set_storage(ctx, kRestoreAuditBase + self, changed);
    if (g_core && g_core->pp_reduce) {
        const PpReduceResult r = g_core->pp_reduce(ctx, opp, reduce);
        j300_set_storage(ctx, kReduceAuditBase + self, static_cast<int>(r));
    }
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1689_nocrit_pp_cycle(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1689, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1689, args,
                     "1689 布局=[owner,target,自回,削敌]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int restore = args.int_args[2];
    const int reduce = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1689,
                     args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(restore >= 0 && reduce >= 0, 1689, args, "需要 自回/削敌 ≥ 0");
    const std::vector<int> payload{self, opp, restore, reduce};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1689, 0, self, -1, EffectArgs(payload), &j300_1689_after_action);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1689;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1689, effect_1689_nocrit_pp_cycle)
