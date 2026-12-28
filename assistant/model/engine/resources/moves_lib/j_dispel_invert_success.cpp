#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "damage_conversion.h"
#include "../absorb.h"

#include <memory>
#include <vector>

namespace {

 
void j10_drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
void j10_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return;
    }
    std::vector<int> slots{0, 1, 2, 3, 4};
    const int n = std::min(want, static_cast<int>(slots.size()));
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, 1441, 0, actor, target, i, static_cast<int>(slots.size()) - 1);
        std::swap(slots[static_cast<std::size_t>(i)], slots[static_cast<std::size_t>(j)]);
        (void)g_core->pp_zero_slot(ctx, target, slots[static_cast<std::size_t>(i)], actor);
    }
}

 

 
EffectResult effect_955_invert_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 955, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 955, args,
                     "955 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && points > 0, 955, args, "需要 点数>0");
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    j10_drain_points(ctx, self, 1 - self, points);
    return EffectResult::kOk;
}

 
EffectResult effect_1043_invert_convert(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1043, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1043, args,
                     "1043 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1043, args, "需要 回合>0");
    if (!g_core || !g_core->stat_reversal || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    damage_conversion::install_rounds(ctx, self, 1043, ctx->round_effect_start_round(self, rounds), rounds);
    return EffectResult::kOk;
}

 
EffectResult j10_dodge_all_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = 1.0f;    
    return EffectResult::kOk;
}

 
EffectResult effect_1069_invert_dodge_all(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1069, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1069, args,
                     "1069 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1069, args, "需要 回合>0");
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
     
    ctx->ws.dodge_rate[self] = 1.0f;
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1069, rounds, {self},
                          &j10_dodge_all_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1350_invert_attack_nullify(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1350, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1350, args,
                     "1350 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1350, args, "需要 回合>0");
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
     
    ctx->grant_skill_invalid(self, 1 - self, -1, 1350, SealKind::SEAL_ATTACK, 0, rounds,
                             false, EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    return EffectResult::kOk;
}

 
EffectResult effect_2297_invert_all_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2297, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2297, args,
                     "2297 布局=[owner,target,提升]");
    const int self = args.int_args[0];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && up > 0, 2297, args, "需要 提升>0");
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, self, up);
    return EffectResult::kOk;
}

 
EffectResult effect_2568_invert_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2568, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2568, args,
                     "2568 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && counts > 0, 2568, args, "需要 次数>0");
    if (!g_core || !g_core->stat_reversal || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    (void)g_core->seal_skill(ctx,  self,  1 - self,  2568,
                              true,  false,  counts,
                              0,  true,
                              -1, EffectScope::ON_STAGE,  false,
                              100,  false);
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_1153_flat_reduce_gate(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1153, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1153, args,
                     "1153 布局=[owner,target,回合,点数]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && points > 0, 1153, args,
                     "需要 回合>0 且 点数>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;    
    }
    using Win = std::pair<int, int>;    
    const int key = 1153000 + self;
    const int start =
        ctx->round_effect_start_round(self, rounds, EffectWindowKind::NextRounds);
    auto win = std::make_shared<Win>(start, start + rounds);
    if (ctx->plugin_storage.count(key)) {
        *std::any_cast<std::shared_ptr<Win>>(ctx->plugin_storage[key]) = *win;
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[key] = win;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, points, win](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            const int rc = c->roundCount;
            if (rc < win->first || rc >= win->second) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;
            }
            d.final -= points;    
            if (d.final < 0) {
                d.final = 0;
            }
        });
    return EffectResult::kOk;
}

 
EffectResult j10_amp_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[self] += pct;
    return EffectResult::kOk;
}

 
EffectResult effect_1183_dispel_amp_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1183, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1183, args,
                     "1183 布局=[owner,target,回合,%]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && pct > 0, 1183, args,
                     "需要 回合>0 且 %>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->ws.damage_add_pct[self] += pct;
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1183, rounds,
                          {self, 1 - self, pct}, &j10_amp_up_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1312_dispel_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1312, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1312, args,
                     "1312 布局=[owner,target,回合,先制]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && bonus > 0, 1312, args,
                     "需要 回合>0 且 先制>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
    Effect effect(1312, 0, self, rounds,
                  EffectArgs(std::vector<int>{self, 1 - self, bonus}),
                  &effect_move_right_priority_bonus);
    const int start_round =
        ctx->round_effect_start_round(self, rounds, EffectWindowKind::NextRounds);
    auto ce = std::make_unique<ContinuousEffect>(effect, State::BATTLE_FIRST_MOVE_RIGHT, self,
                                                 rounds, start_round);
    ce->source_id_ = 1312;
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, self, std::move(ce));
    return EffectResult::kOk;
}

 
EffectResult effect_1352_dispel_all_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1352, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1352, args,
                     "1352 布局=[owner,target,提升]");
    const int self = args.int_args[0];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && up > 0, 1352, args, "需要 提升>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, self, up);
    return EffectResult::kOk;
}

 
EffectResult effect_1392_dispel_break_round(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1392, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1392, args,
                     "1392 布局=[owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1392, args, "需要 owner ∈ {0,1}");
    if (!g_core || !g_core->clear_stat_drops || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->break_round_effects(ctx, 1 - self);
    return EffectResult::kOk;
}

 
EffectResult effect_1441_dispel_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1441, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1441, args,
                     "1441 布局=[owner,target,个数]");
    const int self = args.int_args[0];
    const int slots = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && slots > 0, 1441, args, "需要 个数>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
    j10_zero_random_pp_slots(ctx, 1 - self, slots, self);
    return EffectResult::kOk;
}

 
EffectResult effect_1700_dispel_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1700, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1700, args,
                     "1700 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && counts > 0, 1700, args, "需要 次数>0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  1700,  false,
                        EffectScope::ON_STAGE,  counts,
                         1700);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(955, effect_955_invert_drain)
SKILL_EFFECT(1043, effect_1043_invert_convert)
SKILL_EFFECT(1069, effect_1069_invert_dodge_all)
SKILL_EFFECT(1350, effect_1350_invert_attack_nullify)
SKILL_EFFECT(2297, effect_2297_invert_all_up)
SKILL_EFFECT(2568, effect_2568_invert_seal_attribute)
SKILL_EFFECT(1153, effect_1153_flat_reduce_gate)
SKILL_EFFECT(1183, effect_1183_dispel_amp_up)
SKILL_EFFECT(1312, effect_1312_dispel_priority)
SKILL_EFFECT(1352, effect_1352_dispel_all_up)
SKILL_EFFECT(1392, effect_1392_dispel_break_round)
SKILL_EFFECT(1441, effect_1441_dispel_random_pp_zero)
SKILL_EFFECT(1700, effect_1700_dispel_anomaly_immune)
