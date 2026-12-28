#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <numeric>
#include <vector>

namespace {

 
int bucket_acting_side(const BattleContext* ctx) {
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

 
 
 
void register_after_action_bridge(BattleContext* ctx, int owner, int effect_id,
                                  const std::vector<int>& ints, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, owner, -1, EffectArgs(ints), fn);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

 
bool selected_skill_has_effect(BattleContext* ctx, int owner, int effect_id) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return false;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return false;
    }
    for (const official_data::SkillEffectRecord& rec :
         skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id == effect_id) {
            return true;
        }
    }
    return false;
}

 
 
 
 
 
 
 
EffectResult effect_498_crit_add_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.crit_rate_add[owner] = 100.0f / static_cast<float>(denom);
    return EffectResult::kOk;
}

EffectResult effect_498_crit_rate_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 498, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 498, args,
                     "498 布局=[owner,target,rounds,denom]（int_count>=4）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && denom > 0, 498, args,
                     "需要 rounds>0 且 denom>0");
    ctx->ws.crit_rate_add[owner] = 100.0f / static_cast<float>(denom);    
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 498, rounds,
                          {owner, 1 - owner, denom}, &effect_498_crit_add_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult effect_716_pp_zero_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 716, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 716, args,
                     "716 布局=[owner,target,rounds,count]（int_count>=4）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && count > 0, 716, args,
                     "需要 rounds>0 且 count>0");
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, rounds,  false,
        [owner, count](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
             
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL) || ev.amount <= 0) {
                return;
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1 || attacker == owner) {
                return;
            }
            if (!g_core || !g_core->pp_zero_slot) {
                return;
            }
            const int slots = static_cast<int>(c->getPet(attacker).skills.size());
            if (slots <= 0) {
                return;
            }
            std::vector<int> idx(static_cast<std::size_t>(slots));
            std::iota(idx.begin(), idx.end(), 0);
            const int n = std::min(count, slots);
            for (int i = 0; i < n; ++i) {
                const int j = choose_skill_range(*c, 716, 0, owner, attacker, i, slots - 1, ChanceSingleton::SkipDraw);
                std::swap(idx[static_cast<std::size_t>(i)],
                          idx[static_cast<std::size_t>(j)]);
                (void)g_core->pp_zero_slot(c, attacker, idx[static_cast<std::size_t>(i)],
                                           owner);
            }
        },
        WatcherScope::TEAM);    
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_672_full_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(1 - owner).hp > 0) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) - ctx->getPet(owner).hp);
    return EffectResult::kOk;
}

EffectResult effect_672_defeat_full_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 672, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 672, args,
                     "672 布局=[owner,target]（args_num=0 纯标记）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 672, args, "owner 越界");
    register_after_action_bridge(ctx, owner, 672, {owner, 1 - owner},
                                 &effect_672_full_heal_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_671_damage_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || opp == owner || pct <= 0) {
        return EffectResult::kOk;
    }
    if (bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.attackerId != owner) {
        return EffectResult::kOk;    
    }
    const int final_damage = ctx->resolvedDamage.final;
    if (final_damage <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->has_active_anomaly || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    bool foe_abnormal = false;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, opp, id)) {
            foe_abnormal = true;
            break;
        }
    }
    if (!foe_abnormal) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, final_damage * pct / 100);
    return EffectResult::kOk;
}

EffectResult effect_671_anomaly_damage_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 671, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 671, args,
                     "671 布局=[owner,target,pct]（int_count>=3）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 671, args, "owner 越界");
    register_after_action_bridge(ctx, owner, 671,
                                 {owner, 1 - owner, args.int_args[2]},
                                 &effect_671_damage_drain_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
constexpr int k1117ArmKeyBase = 990551100;    

EffectResult effect_1117_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!selected_skill_has_effect(ctx, owner, 1117)) {
        return EffectResult::kOk;    
    }
    const int max_hp = max_hp_of(ctx, owner);
    if (ctx->getPet(owner).hp * 2 >= max_hp) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 2;
    return EffectResult::kOk;
}

void carry_1117_arm_priority_watcher(BattleContext* ctx, int owner, int skill_slot,
                                     int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    const int key = k1117ArmKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return;    
    }
    ctx->plugin_storage[key] = 1;
    Effect e(1117, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
             &effect_1117_priority_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 1117;
    ce->scope_ = EffectScope::TEAM;    
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
}

 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_923_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || opp == owner || amount <= 0) {
        return EffectResult::kOk;
    }
     
    auto& last = ctx->getPet(owner).on_stage_storage[923001];
    if (any_int_or(last, -1) == ctx->roundCount) return EffectResult::kOk;
    last = ctx->roundCount;
    (void)g_core->drain_hp_amount(ctx, owner, opp, amount);
    return EffectResult::kOk;
}

EffectResult effect_923_first_strike_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 923, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 923, args,
                     "923 布局=[owner,target,rounds,amount]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && rounds > 0 && amount > 0, 923, args,
                     "需要 owner/target ∈ {0,1} 且 rounds>0 且 amount>0");
     
    if (acting_side_is_first(ctx)) {
        effect_923_drain_tick(ctx, EffectArgs(std::vector<int>{owner, opp, amount}));
    }
     
    register_round_effect(ctx, State::BATTLE_FIRST_ACTION_START, owner, 923, rounds,
                          {owner, opp, amount}, &effect_923_drain_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_762_regen_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const auto& stage = ctx->getPet(owner).on_stage_storage;
    if (auto it = stage.find(4865191); it != stage.end() &&
        any_int_or(it->second, -1) == ctx->roundCount) return EffectResult::kOk;
    const int lost = max_hp_of(ctx, owner) - ctx->getPet(owner).hp;
    if (lost <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, lost * pct / 100);
    return EffectResult::kOk;
}

EffectResult effect_762_regen_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 762, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 762, args,
                     "762 布局=[owner,target,rounds,pct]（int_count>=4）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && pct > 0, 762, args,
                     "需要 rounds>0 且 pct>0");
    register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, owner, 762,
                          rounds, {owner, 1 - owner, pct}, &effect_762_regen_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_952_all_stats_double_if_foe_dropped(BattleContext* ctx,
                                                        const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 952, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 952, args,
                     "952 布局=[owner,target,up]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 952,
                     args, "owner/target 越界");
    if (up <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, up);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            all_stats_up(ctx, owner, up);    
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1075_heal_fraction_or_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1075, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1075, args,
                     "1075 布局=[owner,target,denom,low_denom]（int_count>=4）");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && denom > 0 && low_denom > 0, 1075, args,
                     "需要 denom>0 且 low_denom>0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, owner);
    if (ctx->getPet(owner).hp < max_hp / low_denom) {
        (void)g_core->heal_amount(ctx, owner, max_hp - ctx->getPet(owner).hp);    
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_132_power_double_lower_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 132, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 132, args,
                     "132 布局=[owner,target]（args_num=0 纯标记）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 132,
                     args, "owner/target 越界");
    if (ctx->getPet(owner).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(498, effect_498_crit_rate_up);
SKILL_EFFECT(716, effect_716_pp_zero_window);
SKILL_EFFECT(672, effect_672_defeat_full_heal);
SKILL_EFFECT(671, effect_671_anomaly_damage_drain);
SKILL_EFFECT(923, effect_923_first_strike_drain);
SKILL_EFFECT(762, effect_762_regen_window);
SKILL_EFFECT(952, effect_952_all_stats_double_if_foe_dropped);
SKILL_EFFECT(1075, effect_1075_heal_fraction_or_full);
SKILL_EFFECT(132, effect_132_power_double_lower_hp);
CARRY_EFFECT(1117, carry_1117_arm_priority_watcher);

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
