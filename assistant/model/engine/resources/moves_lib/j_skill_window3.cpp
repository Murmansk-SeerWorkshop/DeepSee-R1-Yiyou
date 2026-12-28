 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
int j134_boost_kinds(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

int j134_drain_points(BattleContext* ctx, int owner, int opp, int points) {
    return absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED).lost;
}

 
EffectResult j134_1462_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int pts = j134_boost_kinds(ctx, self) > 0 ? fixed : fixed * 2;
    (void)g_core->fixed_damage(ctx, opp, pts);
    return EffectResult::kOk;
}

 
EffectResult effect_1462_skill_fixed_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1462, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1462, args,
                     "1462 布局=[owner,target,回合,固伤]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int fixed = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1462,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && fixed > 0, 1462, args, "需要 回合/固伤 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1462, rounds, {self, opp, fixed},
                              &j134_1462_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult j134_1927_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int denom = args.int_args[3];
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const bool low = denom > 0 && ctx->getPet(self).hp * denom < max_hp;
    (void)j134_drain_points(ctx, self, opp, low ? points * 2 : points);
    return EffectResult::kOk;
}

 
EffectResult effect_1927_skill_drain_low_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1927, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1927, args,
                     "1927 布局=[owner,target,回合,点数,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1927,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0 && denom > 0, 1927, args,
                     "需要 回合/点数/分母 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1927, rounds, {self, opp, points, denom},
                              &j134_1927_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult j134_1396_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom1 = args.int_args[2];
    const int denom2 = args.int_args[3];
    const int denom3 = args.int_args[4];
    const int max_hp = max_hp_of(ctx, self);
    const bool low = denom2 > 0 && ctx->getPet(self).hp * denom2 < max_hp;
    const int denom = low ? denom3 : denom1;
    if (denom > 0) {
        (void)g_core->drain_hp(ctx, self, opp, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1396_round_drain_shift(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1396, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1396, args,
                     "1396 布局=[owner,target,回合,分母1,分母2,分母3]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1396,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && args.int_args[3] > 0 && args.int_args[4] > 0
                         && args.int_args[5] > 0,
                     1396, args, "需要 回合/分母 > 0");
    const std::vector<int> payload{self, opp, args.int_args[3], args.int_args[4],
                                   args.int_args[5]};
    EffectArgs first(payload);
    (void)j134_1396_tick(ctx, first);    
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1396, rounds - 1,
                                    payload, &j134_1396_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1462, effect_1462_skill_fixed_double);
SKILL_EFFECT(1927, effect_1927_skill_drain_low_double);
SKILL_EFFECT(1396, effect_1396_round_drain_shift);
