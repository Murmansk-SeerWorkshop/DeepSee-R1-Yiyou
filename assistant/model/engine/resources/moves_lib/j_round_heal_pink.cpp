#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>

namespace {

 
EffectResult j30_651_roll_heal(BattleContext* ctx, const EffectArgs& args, int subsite) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int lo = args.int_args[1];
    const int hi = args.int_args[2];
    if (owner < 0 || owner > 1 || lo < 0 || hi < lo) {
        return EffectResult::kOk;
    }
    const int roll = choose_skill_range(*ctx, 651, subsite, owner, owner, lo, hi,
                                        ChanceSingleton::SkipDraw);
    if (roll > 0) {
        (void)g_core->heal_amount(ctx, owner, roll);
    }
    return EffectResult::kOk;
}

EffectResult j30_651_round_tick(BattleContext* ctx, const EffectArgs& args) {
    return j30_651_roll_heal(ctx, args,  1);
}

 
 
EffectResult effect_651_roundly_random_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 651, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 651, args,
                     "651 布局=[owner,target,回合,下限,上限]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int lo = args.int_args[3];
    const int hi = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     651, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && lo >= 0 && hi >= lo, 651, args, "需要 回合>0 且 0≤下限≤上限");
     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    if (start == ctx->roundCount) {
        j30_651_roll_heal(ctx, EffectArgs(std::vector<int>{owner, lo, hi}),  0);
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 651, rounds,
                          {owner, lo, hi}, &j30_651_round_tick);
    return EffectResult::kOk;
}

 
void j30_676_on_skill_used(BattleContext* c, const BattleEvent& ev, int owner, int pct,
                           int start, int expire) {
    if (!c || c->roundCount < start || c->roundCount >= expire) {
        return;    
    }
    if (ev.actor != owner || ev.used_attribute || ev.target < 0 || ev.target > 1) {
        return;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return;
    }
    const auto& stats=c->getPet(owner).numericalProperties;
    const int def_sum = stats[NumericalPropertyIndex::DEFENSE]
        + stats[NumericalPropertyIndex::SPECIAL_DEFENSE];
    const int pink = def_sum * pct / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(c, ev.target, pink, DamageKind::PERCENT_VALUE, owner);
    }
}

 
 
EffectResult effect_676_attack_def_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 676, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 676, args,
                     "676 布局=[owner,target,回合,pct]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     676, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 676, args, "需要 回合/pct > 0");
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    const int expire = start + rounds;
     
    const int duration = (start - ctx->roundCount) + rounds;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, duration,  false,
        [owner, pct, start, expire](BattleContext* c, const BattleEvent& ev) {
            j30_676_on_skill_used(c, ev, owner, pct, start, expire);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(651, effect_651_roundly_random_heal)
SKILL_EFFECT(676, effect_676_attack_def_pink_window)
