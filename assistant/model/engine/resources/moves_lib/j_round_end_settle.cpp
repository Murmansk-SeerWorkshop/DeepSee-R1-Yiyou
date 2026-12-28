 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
inline std::vector<int> j50_pool_six() {
    return {static_cast<int>(AbnormalStatusId::Burn),      static_cast<int>(AbnormalStatusId::Frostbite),
            static_cast<int>(AbnormalStatusId::Poison),    static_cast<int>(AbnormalStatusId::Paralysis),
            static_cast<int>(AbnormalStatusId::Fear),      static_cast<int>(AbnormalStatusId::Sleep)};
}

 
 
EffectResult effect_176_random_six_pool(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 176, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 176, args,
                     "176 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     176, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 176, args, "需要 pct > 0");
    if (!g_core || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    (void)g_core->attach_random_anomalies(ctx, target, j50_pool_six(),  1, pct, owner,
                                          ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
bool j50_not_defeated(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return false;
    }
    const int opp = args.int_args[1];
    if (opp < 0 || opp > 1) {
        return false;
    }
    return ctx->getPet(opp).hp > 0;
}

 
EffectResult j50_644_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!j50_not_defeated(ctx, args)) {
        return EffectResult::kOk;    
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (denom <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int cur = ctx->getPet(target).hp;
    const int amount = cur / denom;
    if (amount > 0 && cur > 0) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult j50_579_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!j50_not_defeated(ctx, args)) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    (void)args.int_args[1];
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
void j50_register_after_action(BattleContext* ctx, int owner, int effect_id, int rounds,
                               std::vector<int> payload, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, effect_id, rounds, payload, fn);
    }
}

 
 
EffectResult effect_644_not_defeat_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 644, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 644, args,
                     "644 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     644, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 644, args, "需要 分母 > 0");
    j50_register_after_action(ctx, owner, 644,  1, {owner, target, denom},
                              &j50_644_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_579_not_defeat_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 579, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 579, args,
                     "579 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     579, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 579, args, "需要 分母 > 0");
     
    constexpr auto when = State::BATTLE_OPPONENT_DEFEAT_STATUS;
    Effect heal(579, 0, owner, -1, EffectArgs(std::vector<int>{owner, target, denom}), &j50_579_tick);
    auto once = std::make_unique<ContinuousEffect>(heal, when, owner, -1, ctx->roundCount);
    once->once_ = true;
    once->source_id_ = 579;
    ctx->register_skill_effect(when, owner, std::move(once));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(176, effect_176_random_six_pool)
SKILL_EFFECT(644, effect_644_not_defeat_drain)
SKILL_EFFECT(579, effect_579_not_defeat_heal)
