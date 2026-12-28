 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
constexpr int kSemanticToEngine[6] = {0, 2, 1, 3, 4, 5};

 
constexpr int kAudit2161Times = 990216100;    
constexpr int kAudit2161Pct   = 990216101;    

 
 
EffectResult j317_2161_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 11 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[9];
    const int pct = args.int_args[10];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
     
    int landed = 0;
    int armed = 0;
    for (int i = 0; i < 6; ++i) {
        const int v = args.int_args[3 + i];
        if (v >= 0) {
            continue;    
        }
        ++armed;
        if (g_core->stat_drop(ctx, opp, kSemanticToEngine[i], -v, self) ==
            StatDropResult::SUCCESS) {
            ++landed;
        }
    }
    if (armed == 0 || landed > 0) {
        return EffectResult::kOk;    
    }
     
     
    if (times > 0 && pct > 0) {
        ctx->grant_attack_boost(self, 2161,  times + 1,  pct, BattleContext::BoostConsumption::OnDeclaration);
        ctx->plugin_storage[kAudit2161Times + self] = times;    
        ctx->plugin_storage[kAudit2161Pct + self] = pct;
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2161_use_window_compensate(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2161, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 11, 2161, args,
                     "2161 布局=[owner,target,rounds,语义序六槽,times,pct]（int_count>=11）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int times = args.int_args[9];
    const int pct = args.int_args[10];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2161,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && times > 0 && pct > 0, 2161, args,
                     "需要 回合/次数/增伤% > 0");
     
     
    std::vector<int> payload{self, opp, rounds};
    for (int i = 0; i < 6; ++i) {
        payload.push_back(args.int_args[3 + i]);
    }
    payload.push_back(times);
    payload.push_back(pct);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 2161, rounds, payload, &j317_2161_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_79_lose_half_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 79, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 79, args,
                     "79 布局=[owner,target]（0 参效果，装载器注入）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 79, args, "需要 owner ∈ {0,1}");
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const int cost = self.hp / 2;
    if (cost > 0) {
        self.hp -= cost;
    }
     
     
    if (g_core && g_core->stat_change) {
        (void)g_core->stat_change(ctx, owner, 1, 2);    
        (void)g_core->stat_change(ctx, owner, 4, 1);    
        (void)g_core->stat_change(ctx, owner, 5, 1);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2161, effect_2161_use_window_compensate);
SKILL_EFFECT(79, effect_79_lose_half_boost);
