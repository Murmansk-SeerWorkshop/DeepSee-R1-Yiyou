#ifndef MOVES_LIB_COMMON_H
#define MOVES_LIB_COMMON_H

 
 
 

#include <effects/effect.h>
#include <effects/continuousEffect.h>
#include <fsm/battleContext.h>
#include <plugin/plugin_interface.h>
#include <plugin/core_api.h>
#include <abnormal-system/abnormal-types.h>

#include <cstdlib>
#include <algorithm>
#include <memory>
#include <vector>
#include <any>
#include "../damage_amp.h"

 
 
 
 
 
inline int any_int_or(const std::any& a, int fallback = 0) {
    if (const int* p = std::any_cast<int>(&a)) {
        return *p;
    }
    return fallback;
}


 
 
inline const CoreApi* g_core = nullptr;

inline const CoreApi& skill_chance_core() {
    if (!g_core) throw std::logic_error("skill chance requires the core API");
    return *g_core;
}

inline bool roll_skill_gate(BattleContext& ctx, int rule, int subsite, int actor, int target,
                           int pass, int total, ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return skill_chance_core().roll_legacy_gate(&ctx, pass, total,
        chance_site(ChanceSiteKind::NativeSkill, rule, subsite, actor, target), singleton);
}

inline int choose_skill_range(BattleContext& ctx, int rule, int subsite, int actor, int target,
                             int low, int high, ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return skill_chance_core().choose_legacy_range(&ctx, low, high,
        chance_site(ChanceSiteKind::NativeSkill, rule, subsite, actor, target), singleton);
}

inline int choose_skill_rejection_slot(BattleContext& ctx, int rule, int subsite, int actor, int target,
                                      std::span<const ChanceOption> options) {
    return skill_chance_core().choose_legacy_rejection_slot(&ctx, options,
        chance_site(ChanceSiteKind::NativeSkill, rule, subsite, actor, target));
}

inline int choose_skill_slot(BattleContext& ctx, int rule, int subsite, int actor, int target,
                            std::span<const ChanceOption> options,
                            ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return skill_chance_core().choose_legacy_slot(&ctx, options,
        chance_site(ChanceSiteKind::NativeSkill, rule, subsite, actor, target), singleton);
}


 
inline EffectResult effect_move_right_priority_bonus(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[2];
    if (owner < 0 || owner > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 

 
 
 
 
 
 
 
 
inline bool selected_skill_is_attack(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    if (ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return false;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(owner).skills.size())) {
        return false;
    }
    return ctx->getPet(owner).skills[static_cast<std::size_t>(idx)].type != SkillType::Attribute;
}

 
 
 
 
inline bool executed_skill_this_round(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->skill_use_seq[owner] > ctx->ws.skill_use_seq_round_start[owner];
}

 
inline bool acted_second(const BattleContext* ctx, int owner) {
    return ctx && owner >= 0 && owner <= 1 && ctx->is_second_mover(owner)
        && executed_skill_this_round(ctx, 1 - owner);
}

 
 
 
 
 
 
inline bool executed_skill_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

inline bool roll_skill_percent(BattleContext& ctx, int effect_id, int subsite_id,
                               int actor, int target, int percent) {
    return skill_chance_core().roll_native_percent(&ctx, ChanceSiteKind::NativeSkill, effect_id, subsite_id,
                                           actor, target, percent);
}

 
 
 
 
 
 
inline bool is_predator(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    if (!g_core || !g_core->restraint_multiplier) {
        return false;
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& opp = ctx->getPet(1 - owner);
     
    return g_core->restraint_multiplier(opp.elementalAttributes.data(),
                                        self.elementalAttributes.data()) > 1.0;
}

 











 
 
 
 
 
inline void all_stats_up(BattleContext* ctx, int owner, int delta) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (g_core && g_core->stat_change) {
            g_core->stat_change(ctx, owner, i, delta);
        }
    }
}

 

























 
 
 
 
 
 
 
 
 
 
 

 
 
 
inline int register_round_effect(BattleContext* ctx, State trigger, int owner, int effect_id,
                          int rounds, std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !fn) {
        return 0;
    }
    Effect e(effect_id, 0, owner, rounds, EffectArgs(std::move(ints)), fn);
    const EffectWindowKind window_kind = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind(effect_id)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(owner, rounds, window_kind);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, rounds, start_round);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
    return start_round;
}

 
 
 
 
 
inline int register_next_rounds_effect(BattleContext* ctx, State trigger, int owner, int effect_id,
                                       int rounds, std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !fn) {
        return 0;
    }
    Effect e(effect_id, 0, owner, rounds, EffectArgs(std::move(ints)), fn);
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, rounds, start);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
    return start;
}

 
inline void pp_zero_all(BattleContext* ctx, int target) {
    if (g_core && g_core->pp_reduce) {
        g_core->pp_reduce(ctx, target, 999);
    }
}

 
 
 
 
 
 
 
 
 
 
 
 
inline bool used_skill_this_round(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;    
    return ctx && owner >= 0 && owner <= 1
        && ctx->roundChoice[owner][0] == kActionSelectSkill;
}

 
inline EffectResult effect_set_damage_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    return EffectResult::kOk;
}

 
 
 
 
inline EffectResult effect_set_damage_amp_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, owner, pct);
    return EffectResult::kOk;
}

 
inline EffectResult effect_set_guaranteed_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int tier = args.int_args[2];
    if (owner < 0 || owner > 1 || tier <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.guaranteed_first[owner] = tier;
    return EffectResult::kOk;
}

 
 
 
 
inline int max_hp_of(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return 1;
    }
    return std::max(1, ctx->getPet(owner).numericalBase[NumericalPropertyIndex::HP]);
}

 
 
inline int heal_max_hp_fraction(BattleContext* ctx, int owner, int denom) {
    if (!ctx || owner < 0 || owner > 1 || denom <= 0 || !g_core || !g_core->heal_amount) {
        return 0;
    }
    const int before = ctx->getPet(owner).hp;
    g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) / denom);
    return ctx->getPet(owner).hp - before;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
inline ApplyAnomalyResult apply_ancient_hit_status(BattleContext* ctx, const EffectArgs& args,
                                            AbnormalStatusId status) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->apply_anomaly_ancient_checked) {
        return ApplyAnomalyResult::INVALID_PARAM;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return ApplyAnomalyResult::INVALID_PARAM;
    }
    return g_core->apply_anomaly_ancient_checked(ctx, target, static_cast<int>(status),
                                                 random_anomaly_duration(), owner, chance,
                                                 ChanceSource::Skill);
}

 
 
inline bool acting_side_is_first(BattleContext* ctx) {
    if (!ctx) {
        return false;
    }
    const int v = static_cast<int>(ctx->currentState);
    return v >= static_cast<int>(State::BATTLE_FIRST_ACTION_START)
        && v <= static_cast<int>(State::BATTLE_FIRST_MOVER_DEATH);
}

#endif  

 
 
 
 
 
 
#define EFFECT_ARG_GUARD(cond, effect_id, args, note)                                \
    do {                                                                             \
        if (!(cond)) {                                                               \
            if (ctx != nullptr) {                                                    \
                ctx->report_effect_arg_fault((effect_id), (args).int_args,           \
                                             (args).int_count, (note));              \
            }                                                                        \
            return EffectResult::kOk;                                                \
        }                                                                            \
    } while (0)
