 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
#include "foe_bound.h"
#include "common.h"
#include "feedback_reset.h"
#include "use_window.h"
#include "../absorb.h"
#include "ade_d43d5761_carrier.h"
#include <limits>
#include "../ade_d43d5761_viers.h"
#include "round_guard.h"
#include "limited_skill.h"

#include <functional>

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

 
int pet_int(const ElfPet& pet, int key, int def = 0) {
    const auto it = pet.soulmark_storage.find(key);
    if (it == pet.soulmark_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}
void set_pet_int(ElfPet& pet, int key, int value) {
    pet.soulmark_storage[key] = value;
}

 
int storage_int(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}
void set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
 
 
 
constexpr int kScaleR = 4501;
constexpr int kScaleY = 4502;
constexpr int kScaleB = 4503;

bool has_scale(BattleContext* ctx, int owner, int key) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return pet_int(ctx->getPet(owner), key) > 0;
}
bool has_white(BattleContext* ctx, int owner) {
    auto &mem = ctx->getPet(owner).on_stage_storage;
    return mem.count(4504) && any_int_or(mem.at(4504)) > 0;
}
bool has_rw(BattleContext* ctx, int owner) {    
    return has_scale(ctx, owner, kScaleR) || has_white(ctx, owner);
}
bool has_yw(BattleContext* ctx, int owner) {    
    return has_scale(ctx, owner, kScaleY) || has_white(ctx, owner);
}
bool has_bw(BattleContext* ctx, int owner) {    
    return has_scale(ctx, owner, kScaleB) || has_white(ctx, owner);
}
bool has_any_scale(BattleContext* ctx, int owner) {
    return has_scale(ctx, owner, kScaleR) || has_scale(ctx, owner, kScaleY)
        || has_scale(ctx, owner, kScaleB) || has_white(ctx, owner);
}
int scale_count(BattleContext* ctx, int owner) {
    return (has_scale(ctx, owner, kScaleR) ? 1 : 0) + (has_scale(ctx, owner, kScaleY) ? 1 : 0)
        + (has_scale(ctx, owner, kScaleB) ? 1 : 0);
}

 
EffectResult effect_1996_red_scale(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    set_pet_int(ctx->getPet(args.int_args[0]), kScaleR, 1);
    return EffectResult::kOk;
}
EffectResult effect_1997_yellow_scale(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    set_pet_int(ctx->getPet(args.int_args[0]), kScaleY, 1);
    return EffectResult::kOk;
}
EffectResult effect_1998_blue_scale(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    set_pet_int(ctx->getPet(args.int_args[0]), kScaleB, 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_479_hp_cost_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int loss = args.int_args[2];
    const int dmg = args.int_args[3];
    const int threshold = args.int_args[4];
    const int remain = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || loss <= 0 || dmg <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    if (self.hp < threshold) {
         
         
        self.hp = std::min(std::max(1, remain),
                           std::max(1, self.numericalBase[NumericalPropertyIndex::HP]));
    } else {
        self.hp -= loss;
    }
    (void)g_core->fixed_damage(ctx, target, dmg);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1865_self_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->attach_random_anomalies(ctx, owner, anomaly_pool_all(), count,
                                           100, owner, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1191_self_all_stats_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int n = args.int_args[2];
    if (owner < 0 || owner > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, owner, i, n, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
constexpr int k613SidBase = 99450010;
constexpr int k613EndBase = 99450020;

void eval_613(BattleContext* ctx, int me, int seal_elem, int round) {
    if (!ctx) {
        return;
    }
    const int opp = 1 - me;
    bool hit = false;
    if (ctx->roundChoice[opp][0] == 1  ) {
        const int idx = ctx->roundChoice[opp][1];
        if (idx >= 0 && idx < static_cast<int>(ctx->getPet(opp).skills.size())) {
            const Skills& used = ctx->getPet(opp).skills[static_cast<std::size_t>(idx)];
             
             
            if (used.type != SkillType::Attribute
                && (used.element[0] == seal_elem || used.element[1] == seal_elem)) {
                hit = true;
            }
        }
    }
    const int key = k613SidBase + me;
    if (hit) {
        const int sid = ctx->rule_center_.grant_attack_nullify(
             me,  613,  opp,
             1, round, EffectScope::ON_STAGE,
            ctx->round_effect_valid_id[me]);
        set_storage_int(ctx, key, sid);
    } else if (const int sid = storage_int(ctx, key); sid > 0) {
        ctx->rule_center_.revoke(sid);
        set_storage_int(ctx, key, 0);
    }
}

EffectResult effect_613_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int me = args.int_args[0];
    const int elem = args.int_args[2];
    const int end = args.int_args[3];
    if (me < 0 || me > 1 || ctx->roundCount >= end) {
        return EffectResult::kOk;    
    }
    eval_613(ctx, me, elem, ctx->roundCount);
    return EffectResult::kOk;
}

EffectResult effect_613_seal_typed_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int me = args.int_args[0];
    const int rounds = args.int_args[2];
    const int elem = args.int_args[3];
    if (me < 0 || me > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int end = ctx->round_effect_start_round(me, rounds, EffectWindowKind::InRounds)
        + rounds;
    set_storage_int(ctx, k613EndBase + me, end);
     
    eval_613(ctx, me, elem, ctx->roundCount);
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, me, 613, rounds,
                          {me, 0, elem, end}, &effect_613_tick);
    return EffectResult::kOk;
}

 
 
 
 
constexpr int k1999SidBase = 99450030;
constexpr int k1999EndBase = 99450040;
constexpr int k1999ElemBase = 99450060;    
constexpr int k1999WatchGuard = 99450050;

void eval_1999(BattleContext* ctx, int me, int elem, int round, int end) {
    if (!ctx || round >= end) {
        return;
    }
    const int opp = 1 - me;
    const int* view = ctx->ws.view_elementalAttributes[opp];
    const bool hit = view[0] == elem || view[1] == elem;
    const int key = k1999SidBase + me;
    if (hit) {
        const int sid = ctx->rule_center_.grant_attack_nullify(
             me,  1999,  me,
             1, round, EffectScope::ON_STAGE,
            ctx->round_effect_valid_id[me]);
        set_storage_int(ctx, key, sid);
    } else if (const int sid = storage_int(ctx, key); sid > 0) {
        ctx->rule_center_.revoke(sid);
        set_storage_int(ctx, key, 0);
    }
}

EffectResult effect_1999_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int me = args.int_args[0];
    const int elem = args.int_args[2];
    const int end = args.int_args[3];
    if (me < 0 || me > 1) {
        return EffectResult::kOk;
    }
    set_storage_int(ctx, k1999ElemBase + me, elem);    
    eval_1999(ctx, me, elem, ctx->roundCount, end);
    return EffectResult::kOk;
}

EffectResult effect_1999_my_attack_null_vs_type(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int me = args.int_args[0];
    const int rounds = args.int_args[2];
    const int elem = args.int_args[3];
    if (me < 0 || me > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int end = ctx->round_effect_start_round(me, rounds, EffectWindowKind::InRounds)
        + rounds;
    set_storage_int(ctx, k1999EndBase + me, end);
    set_storage_int(ctx, k1999ElemBase + me, elem);
    eval_1999(ctx, me, elem, ctx->roundCount, end);
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, me, 1999, rounds,
                          {me, 0, elem, end}, &effect_1999_tick);
     
    if (!ctx->plugin_storage.count(k1999WatchGuard + me)) {
        ctx->plugin_storage[k1999WatchGuard + me] = 1;
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, me, ctx->roundCount,  0,
             false,
            [me](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != 1 - me) {
                    return;    
                }
                if (!c->plugin_storage.count(k1999EndBase + me)
                    || !c->plugin_storage.count(k1999ElemBase + me)) {
                    return;
                }
                eval_1999(c, me, storage_int(c, k1999ElemBase + me), c->roundCount,
                          storage_int(c, k1999EndBase + me));
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1984_attack_damage_reduce_window(BattleContext* ctx,
                                                     const EffectArgs& args) {
    return round_guard::apply<1984>(ctx, args, &effect_1984_attack_damage_reduce_window);
}

 
 
 
EffectResult effect_1985_damage_amp_scales(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    if (has_rw(ctx, owner)) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1986_attach_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx && args.int_args && args.int_count >= 3, 1986, args, "缺固定伤害");
    const int owner = args.int_args[0], target = args.int_args[1];
    if (ctx->getPet(target).hp > 0)
        g_core->deal_pink_damage(ctx, target, args.int_args[2] * (has_rw(ctx, owner) ? 2 : 1),
                                 DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

EffectResult effect_1987_attach_percent(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx && args.int_args && args.int_count >= 3, 1987, args, "缺百分比伤害");
    const int owner = args.int_args[0], target = args.int_args[1];
     
    const int rate = args.int_args[2] * (has_rw(ctx, owner) ? 2 : 1);
    if (ctx->getPet(target).hp > 0)
        g_core->deal_pink_damage(ctx, target, max_hp_of(ctx, owner) * rate / 100,
                                 DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1988_random_anomalies_scales(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> pool = has_yw(ctx, owner) ? anomaly_pool_control()
                                                     : anomaly_pool_all();
    (void)g_core->attach_random_anomalies(ctx, target, pool, count,
                                           100, owner,
                                          ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1989_clear_shield_hood(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(target);
    const int removed = foe.shield_bank_.total() + foe.hood_bank_.total();
    if (removed <= 0) {
        return EffectResult::kOk;
    }
    foe.shield_bank_.clear();
    foe.hood_bank_.clear();
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, owner, target,
                                        removed});
    return EffectResult::kOk;
}

 
EffectResult effect_1990_all_stats_down_scales(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int n = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    const int amount = has_bw(ctx, owner) ? n * 2 : n;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, amount, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1991_all_stats_up_scales(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int n = args.int_args[2];
    if (owner < 0 || owner > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, has_any_scale(ctx, owner) ? n * 2 : n);
    return EffectResult::kOk;
}

 
EffectResult effect_1992_grant_three_scales(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || has_any_scale(ctx, owner)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    set_pet_int(self, kScaleR, 1);
    set_pet_int(self, kScaleY, 1);
    set_pet_int(self, kScaleB, 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1993_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int dmg = args.int_args[2];
    if (owner < 0 || owner > 1 || dmg <= 0 || !executed_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    const bool in_effect = ctx->currentState == State::BATTLE_FIRST_SKILL_EFFECT ||
                           ctx->currentState == State::BATTLE_SECOND_SKILL_EFFECT;
    if (in_effect == ctx->ws.skill_resolution_flags[owner].allowAttackDamagePipeline)
        return EffectResult::kOk;
    if (ctx->getPet(1 - owner).hp > 0) {
        (void)g_core->deal_true_damage(ctx, 1 - owner, dmg, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_1993_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int dmg = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || dmg <= 0) {
        return EffectResult::kOk;
    }
    for (const State st :
         {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT,
          State::BATTLE_FIRST_ATTACK_DAMAGE, State::BATTLE_SECOND_ATTACK_DAMAGE}) {
        register_window_from_now(ctx, st, owner, 1993, rounds, {owner, 0, dmg},
                              &effect_1993_tick);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1994_preempt_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[2];
    if (owner < 0 || owner > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

EffectResult effect_1994_nullify_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.priority_nullified[target] = true;
    return EffectResult::kOk;
}

EffectResult effect_1994_scales_preempt_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int per_scale = args.int_args[3];
    const int lock_rounds = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || per_scale < 0 || lock_rounds <= 0) {
        return EffectResult::kOk;
    }
    const int bonus = per_scale * scale_count(ctx, owner);
    if (bonus > 0) {
        register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1994,
                                    rounds, {owner, 0, bonus}, &effect_1994_preempt_tick);
    }
    if (has_white(ctx, owner)) {
        const int lock_start = ctx->round_effect_start_round(owner, lock_rounds,
                                                             EffectWindowKind::NextRounds);
        ctx->rule_center_.grant_switch_lock(owner, 1994,  1 - owner,
                                            lock_rounds, lock_start, EffectScope::ON_STAGE,
                                            ctx->round_effect_valid_id[owner], true);  
         
         
        Effect e(1994, 0, owner, lock_rounds, EffectArgs(std::vector<int>{1 - owner, 0}),
                 &effect_1994_nullify_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT,
                                                     owner, lock_rounds, lock_start);
        ce->source_id_ = 1994 * 10 + 7;
        ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
    }
    return EffectResult::kOk;
}


 
 
 
 

 
int count_boost_kinds_c(BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
EffectResult effect_200_boost_cond_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (count_boost_kinds_c(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_403_spatk_speed_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int chance = args.int_args[2];
    const int up = args.int_args[3];
    if (owner < 0 || owner > 1 || up <= 0) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 403, 0, owner, owner, chance)) {
        return EffectResult::kOk;    
    }
    const int amount = (ctx->ws.view_elementalAttributes[owner][0]
                            == ctx->ws.view_elementalAttributes[1 - owner][0])
                           ? up * 2
                           : up;
    (void)g_core->stat_change(ctx, owner, 1  , amount);
    (void)g_core->stat_change(ctx, owner, 4  , amount);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_464_predator_burn(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!is_predator(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, target, static_cast<int>(AbnormalStatusId::Burn),
                                        random_anomaly_duration(), owner, chance,
                                        ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_870_drain_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->drain_hp_amount(ctx, owner, target, amount);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1055_clear_boosts_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    const int start = ctx->roundCount + 1;
    foe_bound::seal(ctx, owner, 1055, SealKind::SEAL_ATTACK, rounds, false, start);
    return EffectResult::kOk;
}

 
 
 
constexpr int k1072Move = 1800040;
constexpr int k1072Uses = 1800041;
constexpr int k1072Watcher = 1800042;   
void track_1072(BattleContext* ctx, int owner, int, int id) {
    if (!ctx->plugin_storage.try_emplace(k1072Watcher + owner, true).second) return;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, 0, false,
        [owner, id](BattleContext* c, const BattleEvent& e) {
            if (e.actor != owner) return;
            auto& pet = c->getPet(owner);
            if (pet_int(pet, k1072Move) == e.skill_id) {
                set_pet_int(pet, k1072Uses, pet_int(pet, k1072Uses) + 1);
                return;
            }
            pet.soulmark_storage.erase(k1072Move);
            pet.soulmark_storage.erase(k1072Uses);
            for (const auto& skill : pet.skills) {
                if (skill.id != e.skill_id) continue;
                for (const auto& rec : skill.rawEffectRecords) {
                    if (rec.effect_id != id) continue;
                    set_pet_int(pet, k1072Move, e.skill_id);
                    set_pet_int(pet, k1072Uses, 1);
                    return;
                }
            }
        }, WatcherScope::TEAM, 0, id, BattleCallbackCopy::Audited);
}
EffectResult effect_1072_growing_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int growth = args.int_args[3];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || base <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const int uses = pet_int(self, k1072Uses);
    const int pct = std::min(cap, base + std::max(0, uses - 1) * growth);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int value = self.hp * pct / 100;
    if (value > 0) {
        (void)g_core->deal_pink_damage(ctx, target, value, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1955_heal_off_field(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[owner]) {
            continue;    
        }
        ElfPet& ally = ctx->seerRobot[owner].elfPets[slot];
        if (ally.hp <= 0) {
            continue;    
        }
        ally.hp = std::min(ally.hp + amount,
                           std::max(1, ally.numericalBase[NumericalPropertyIndex::HP]));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1510_switch_punish_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int count = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || count <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 1510, EventType::EVENT_ENTER_STAGE, rounds,
        [owner, chance, count](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - owner || ev.switch_cause != static_cast<int>(SwitchCause::ACTIVE)
                || !g_core || !g_core->attach_random_anomalies) return;
            (void)g_core->attach_random_anomalies(c, ev.actor, anomaly_pool_all(), count, chance,
                                                  owner, ChanceSource::Skill);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_746_opp_heal_mirror_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int numer = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || numer <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 746, EventType::EVENT_HEAL_RESTORED, rounds,
        [owner, numer](BattleContext* c, const BattleEvent& ev) {
            if (ev.target == 1 - owner && ev.amount > 0 && c->getPet(owner).hp > 0
                && g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(c, owner, ev.amount * numer / 5);
            }
        });
    return EffectResult::kOk;
}

 
 
 
 
 
constexpr int k1754ShieldSource = 1754;
constexpr int k1754PendingBase = 99460060;    

EffectResult effect_1754_settle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int dmg = args.int_args[2];
    const int arm_round = args.int_args[3];
    if (owner < 0 || owner > 1 || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    if (storage_int(ctx, k1754PendingBase + owner) <= 0) {
        return EffectResult::kOk;
    }
    set_storage_int(ctx, k1754PendingBase + owner, 0);
    if (ctx->getPet(1 - owner).hp > 0) {
        (void)g_core->fixed_damage(ctx, 1 - owner, dmg);
    }
    ctx->grant_attack_boost(owner, 1754,  args.int_args[4],
                             100);
    return EffectResult::kOk;
}

EffectResult effect_1754_shield_break_bonus(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield = args.int_args[2];
    const int dmg = args.int_args[3];
    if (owner < 0 || owner > 1 || shield <= 0 || dmg <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
     
    const int boost_count = args.int_args[4];
    self.shield_bank_.add( 0, shield, k1754ShieldSource,  0);
    set_storage_int(ctx, k1754PendingBase + owner, 0);
     
    limited_skill::watch(ctx, owner, 1754, EventType::EVENT_SHIELD_BROKEN, WatcherScope::ON_STAGE, 0,
        [owner, dmg, boost_count](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return false;
            }
            ElfPet& me = c->getPet(owner);
            if (me.shield_bank_.quantity_of(k1754ShieldSource) > 0) {
                return false;    
            }
            set_storage_int(c, k1754PendingBase + owner, 1);
            for (const State st : {State::BATTLE_ROUND_END}) {
                Effect e(1754, 0, owner, 1, EffectArgs(std::vector<int>{owner, 0, dmg,
                                                                        c->roundCount,
                                                                        boost_count}),
                         &effect_1754_settle);
                auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                             c->roundCount);
                ce->source_id_ = 1754;
                c->register_skill_effect(st, owner, std::move(ce));
            }
            return true;
        });
    return EffectResult::kOk;
}

 
constexpr int k1388HoodSource = 1388;

EffectResult effect_1388_hood_break_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int hood = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || hood <= 0 || seal_rounds <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    self.hood_bank_.add( 0, hood, k1388HoodSource,  0);
    limited_skill::watch(ctx, owner, 1388, EventType::EVENT_SHIELD_BROKEN, WatcherScope::ON_STAGE, 0,
        [owner, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return false;
            }
            if (c->getPet(owner).hood_bank_.quantity_of(k1388HoodSource) > 0) {
                return false;
            }
             
            c->grant_skill_invalid(owner, 1 - owner, -1, 1388, SealKind::SEAL_ATTACK,
                                   0, seal_rounds, false);
            return true;
        });
    return EffectResult::kOk;
}

 
 
 
int c2109_remain(const ElfPet& pet) {
    const auto it = pet.on_stage_storage.find(4602);
    if (it == pet.on_stage_storage.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}
void c2109_set_remain(ElfPet& pet, int n) {
    pet.on_stage_storage[4602] = n;
}

EffectResult effect_2109_immune_then_clear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  2109 * 10 + 1,
                         false, EffectScope::ON_STAGE,  counts,
                         2109);
    c2109_set_remain(ctx->getPet(owner), counts);
    const int watch_key = 99460070 + owner;
    if (ctx->plugin_storage.count(watch_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[watch_key] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_IMMUNED, owner, ctx->roundCount,  0,
         false,
        [owner, target](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
            ElfPet& host = c->getPet(owner);
            const int remain = c2109_remain(host);
            if (remain <= 0) {
                return;    
            }
            c2109_set_remain(host, remain - 1);
            if (g_core && g_core->break_round_effects) {
                (void)g_core->break_round_effects(c, target);
            }
            if (g_core && g_core->clear_stat_boosts) {
                (void)g_core->clear_stat_boosts(c, target);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1211_clear_both_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts
        || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield = args.int_args[2];
    if (owner < 0 || owner > 1 || shield <= 0) {
        return EffectResult::kOk;
    }
    int cleared = 0;
    for (const int side : {owner, 1 - owner}) {
        cleared += g_core->clear_stat_boosts_as(ctx, side, owner);
        cleared += g_core->clear_stat_drops(ctx, side);
    }
    if (cleared <= 0) {
        return EffectResult::kOk;    
    }
    ctx->getPet(owner).shield_bank_.add( 0, shield,  1211,
                                         0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1850_grant_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int arm_round = args.int_args[3];
    if (owner < 0 || owner > 1 || bucket_acting_side(ctx) != owner
        || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
     
     
     
     
    ctx->grant_attack_boost(owner, 1850,  args.int_args[1] + 1,
                             args.int_args[2], BattleContext::BoostConsumption::OnDeclaration, BattleContext::BoostStage::General);
    return EffectResult::kOk;
}

EffectResult effect_1850_break_rounds_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || count <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    bool success = false;
    for (const int side : {owner, 1 - owner}) {
        if (g_core->break_round_effects(ctx, side) == BreakResult::SUCCESS) {
            success = true;
        }
    }
    if (!success) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, count, pct, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1850, 0, owner, 1, EffectArgs(payload), &effect_1850_grant_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1850;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1192_feedback_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_drop
        || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int landed = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = ctx->ability_levels[owner][i];
        if (level >= 0) {
            continue;
        }
        if (g_core->stat_drop(ctx, target, i, -level, owner) == StatDropResult::SUCCESS) {
            ++landed;
        }
    }
     
    finish_drop_feedback(ctx, owner, landed > 0);
    return EffectResult::kOk;
}

 
EffectResult effect_1447_hp_high_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= max_hp_of(ctx, owner) / denom) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1135_low_hp_full_heal_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount
        || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (1LL * self.hp * denom >= max_hp_of(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int before = self.hp;
    (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) - self.hp);
    const int healed = ctx->getPet(owner).hp - before;
    if (healed > 0 && ctx->getPet(target).hp > 0) {
        (void)g_core->fixed_damage(ctx, target, healed);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1469_pink_amp_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    ctx->rule_center_.grant_carrier(owner, 1469, rounds, start, EffectScope::ON_STAGE,
                                     ctx->round_effect_valid_id[owner]);
    auto& mem = ctx->getPet(owner).on_stage_storage;
    const bool installed = mem.contains(1469);
    mem[1469] = pct;
    if (!installed) {
        ctx->register_pink_damage_effect(
            PinkDamagePhase::AMP, owner,
            [](BattleContext* c, int side) {
                auto& p = c->resolvedPink;
                if (p.actor != side || p.final <= 0 ||
                    !c->rule_center_.has_carrier(side, 1469, c->roundCount)) return;
                const auto& values = c->getPet(side).on_stage_storage;
                if (auto it = values.find(1469); it != values.end())
                    p.final += p.final * std::any_cast<int>(it->second) / 100;
            }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 

 

EffectResult effect_190_hit_clear_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx,owner,190,limited_skill::kAttackedEvents,rounds,
        [owner](BattleContext* c,const BattleEvent& e){
            if(limited_skill::attacked(c,e,owner,190))
                g_core->clear_stat_boosts_as(c,e.actor,owner);
        });
    return EffectResult::kOk;
}

 
 
constexpr int k406EndBase = 99400020;
constexpr int k406GuardBase = 99400022;

EffectResult effect_406_hit_heal_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int amount = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    const int end = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds)
        + rounds;
    set_storage_int(ctx, k406EndBase + owner, end);
    if (!ctx->plugin_storage.count(k406GuardBase + owner)) {
        set_storage_int(ctx, k406GuardBase + owner, 1);
        for (const EventType type : limited_skill::kAttackedEvents) ctx->event_center_.register_watcher(
            type, owner, ctx->roundCount,  0,
             false,
            [owner, chance, amount](BattleContext* c, const BattleEvent& ev) {
                if (!limited_skill::attacked(c, ev, owner, 406)) {
                    return;
                }
                const int end2 = storage_int(c, k406EndBase + owner, -1);
                if (end2 < 0 || c->roundCount >= end2) {
                    return;    
                }
                if (roll_skill_percent(*c, 406, 0, owner, owner, chance)) {
                    (void)g_core->heal_amount(c, owner, amount);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_412_pp_free_low_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp >= max_hp_of(ctx, owner) / denom) {
        return EffectResult::kOk;    
    }
    ctx->ws.skill_pp_cost_multiplier[owner] = 0;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1347_reverse_else_clear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->stat_boost_reversal || !g_core->apply_anomaly_checked
        || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (g_core->stat_boost_reversal(ctx, target) == StatReversalResult::REVERSED) {
        (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                            owner,  100, ChanceSource::Skill);
        return EffectResult::kOk;
    }
    (void)g_core->clear_stat_boosts(ctx, target);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1524_feedback_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_drop
        || !g_core->clear_stat_drops || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int landed = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = ctx->ability_levels[owner][i];
        if (level >= 0) {
            continue;
        }
        if (g_core->stat_drop(ctx, target, i, -level, owner) == StatDropResult::SUCCESS) {
            ++landed;
        }
    }
    finish_drop_feedback(ctx, owner, landed > 0);
    if (landed == 0) return EffectResult::kOk;
    ElfPet& self = ctx->getPet(owner);
    if (self.hp > 0) {
        (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) - self.hp);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
constexpr int k1767SaveBase = 99400040;    
constexpr int k1767MaskBase = 99400046;    

EffectResult effect_1767_view_restore(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_1767_view_flip(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;    
    }
    const int foe = 1 - owner;
    int mask = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = ctx->ws.view_levels[foe][i];
        if (level > 0) {
            set_storage_int(ctx, k1767SaveBase + owner * 8 + i, level);
            ctx->ws.view_levels[foe][i] = -level;
            mask |= (1 << i);
        }
    }
    set_storage_int(ctx, k1767MaskBase + owner, mask);
    if (mask == 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1767, 0, owner, 1, EffectArgs(payload), &effect_1767_view_restore);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1767;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

EffectResult effect_1767_view_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    const int foe = 1 - owner;
    const int mask = storage_int(ctx, k1767MaskBase + owner, 0);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (mask & (1 << i)) {
            ctx->ws.view_levels[foe][i] = storage_int(ctx, k1767SaveBase + owner * 8 + i, 0);
        }
    }
    set_storage_int(ctx, k1767MaskBase + owner, 0);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2228_pink_reduce_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
     
    const int bound_epoch = ctx->round_effect_valid_id[1 - owner];
    ctx->rule_center_.grant_carrier(1 - owner, 2228, rounds, start, EffectScope::ON_STAGE, bound_epoch);
    ctx->register_pink_damage_effect(
        PinkDamagePhase::REDUCE_EXTRA, owner,
        [owner, bound_epoch, pct, start, expire, epoch = ctx->watcher_valid_id[1 - owner]](BattleContext* c, int bucket_owner) {
            if (!c || c->round_effect_valid_id[1 - owner] != bound_epoch || bucket_owner != owner || c->resolvedPink.target != owner
                || c->resolvedPink.actor != 1 - owner || c->resolvedPink.final <= 0) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire || c->watcher_valid_id[1 - owner] != epoch) {
                return;
            }
            c->resolvedPink.final = c->resolvedPink.final * (100 - pct) / 100;
        }, EffectScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2492_clear_banks_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int lock_rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || lock_rounds <= 0) {
        return EffectResult::kOk;
    }
    const int target = 1 - owner;
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(target);
    const int self_total = self.shield_bank_.total() + self.hood_bank_.total();
    const int foe_total = foe.shield_bank_.total() + foe.hood_bank_.total();
    const int shields=self.shield_bank_.total()+foe.shield_bank_.total();
    const int hoods=self.hood_bank_.total()+foe.hood_bank_.total();
    self.shield_bank_.clear();
    self.hood_bank_.clear();
    foe.shield_bank_.clear();
    foe.hood_bank_.clear();
    if (self_total > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, owner, owner,
                                            self_total});
    }
    if (foe_total > 0) {
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN, owner, target,
                                            foe_total});
    }
    if (shields != hoods) {
        return EffectResult::kOk;    
    }
    ctx->rule_center_.grant_switch_lock(owner,  2492, target,
                                        lock_rounds, ctx->round_effect_start_round(owner, lock_rounds),
                                        EffectScope::ON_STAGE,
                                        ctx->round_effect_valid_id[target]);
     
    foe_bound::seal(ctx, owner, 2492, SealKind::SEAL_ATTRIBUTE, lock_rounds,  false,
                    ctx->round_effect_start_round(owner, lock_rounds));
    return EffectResult::kOk;
}

 
 
 
 
EffectResult drain2493(BattleContext* c,const EffectArgs& a){
    const int s=a.int_args[0];
    absorb_hp::take(c,s,1-s,a.int_args[1],DamageKind::TRUE_DMG);
    return EffectResult::kOk;
}
EffectResult effect_2493_pp_restore_drain(BattleContext* c,const EffectArgs& a){
    if(!c || !a.int_args || a.int_count<7)return EffectResult::kOk;
    const int s=a.int_args[0],t=1-s;
    int points=0;
    for(int i=0;i<5;i++)points+=g_core->pp_restore_points(c,s,i,a.int_args[2]);
    if(a.int_args[3]<=0 || a.int_args[5]<=0)return EffectResult::kOk;
     
    const int level=c->roundChoice[t][0]==1?std::max(0,c->ws.preemptive_level[s]):0;
    int amount=points/a.int_args[3]*a.int_args[4];
    for(int i=0;i<level/a.int_args[5]*a.int_args[6];i++)amount=std::min(max_hp_of(c,t),amount*2);
    if(amount<=0)return EffectResult::kOk;
    for(auto st:{State::BATTLE_FIRST_AFTER_ACTION,State::BATTLE_SECOND_AFTER_ACTION})
        register_round_effect(c,st,s,2493,1,{s,amount},drain2493);
    return EffectResult::kOk;
}

 
void track_last_hit(BattleContext* ctx, int owner, int, int) {
    if (ctx->plugin_storage.contains(99400032 + owner)) return;
    ctx->plugin_storage[99400032 + owner] = true;
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
        0, false, [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor != 1-owner || ev.amount <= 0 ||
                ev.damage_kind != int(DamageKind::NORMAL)) return;
            auto& h = viers09::current(c, owner);
            h.hit = c->roundCount;
            h.attack = c->ws.battle_attrs[ev.actor][c->ws.skill_type_view[ev.actor] == 1
                ? NumericalPropertyIndex::SPECIAL_ATTACK : NumericalPropertyIndex::PHYSICAL_ATTACK];
        }, WatcherScope::TEAM);
}
bool c_hit_last_round(BattleContext* ctx, int owner) {
    return viers09::previous(ctx, viers09::current(ctx, owner).hit);
}

EffectResult effect_2494_last_hit_rider(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core
        || !g_core->deal_attribute_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int points = args.int_args[2];
    const int elem = args.int_args[3];
    const int per_points = args.int_args[4];
    const int max_doubles = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || points <= 0 || elem <= 0
        || per_points <= 0) {
        return EffectResult::kOk;
    }
    if (!c_hit_last_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int doubles = viers09::current(ctx, owner).attack / per_points * max_doubles;
     
    const bool deity = ctx->ws.skill_element_grant_valid[owner]
        && ctx->ws.skill_element_grant[owner][0] == 223;
    const int element[2] = {deity ? 223 : elem, 0};
    int damage=points;
    for(int i=0;i<doubles;i++){
        if(damage>std::numeric_limits<int>::max()/3){damage=std::numeric_limits<int>::max()/3;break;}
        damage*=2;
    }
    if(deity)damage=damage*3/2;
    (void)g_core->deal_attribute_damage(ctx,target,damage,element,owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2495_no_hit_banks(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (c_hit_last_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int value = max_hp_of(ctx, owner) * pct / 100;
    if (value <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    self.shield_bank_.add( 0, value,  2495,  0);
    self.hood_bank_.add( 0, value,  2495,  0);
    return EffectResult::kOk;
}

 
EffectResult effect_2497_dispel_self(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core
        || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    int immune=viers09::current(ctx,owner).immune;
    bool matched=immune>=0 && g_core->has_active_anomaly(ctx,owner,immune);
    (void)g_core->dispel_active_anomalies(ctx, owner);
    if(matched && !g_core->has_active_anomaly(ctx,owner,immune))
        ctx->grant_immunity(owner,ImmunityType::ANOMALY,coverage_all(),1ULL<<immune,
                            0,249700+immune,false,EffectScope::TEAM,0,2497,ImmunityTier::Ancient);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2498_break_rounds_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core || !g_core->break_round_effects
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly_a = args.int_args[2];
    const int anomaly_b = args.int_args[3];
    const int per_kind = args.int_args[4];
    const int times = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || per_kind <= 0 || times <= 0
        || !is_valid_abnormal_status_id(anomaly_a) || !is_valid_abnormal_status_id(anomaly_b)) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS) return EffectResult::kOk;
    int missed = 0;
    for (const int anomaly : {anomaly_a, anomaly_b}) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, target, anomaly, random_anomaly_duration(), owner,  100,
            ChanceSource::Skill);
        if (!anomaly_triggered(r)) {
            ++missed;
        }
    }
    const int doublings = (missed / per_kind) * times;
    if (doublings > 0) {
         
        const int shift = std::min(doublings, 30);
        ctx->grant_attack_boost(owner, 2498,  1,
                                 100 * ((1 << shift) - 1));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2156_clear_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core ||
        !g_core->consume_shield || !g_core->apply_anomaly_checked) return EffectResult::kOk;
    const auto* p = args.int_args;
    const int owner = p[0], target = p[1];
    if (owner < 0 || owner > 1 || target != 1-owner || p[2] < 0 || p[2] > 100 ||
        !is_valid_abnormal_status_id(p[3]) || p[4] <= 0) return EffectResult::kOk;
    const int shield = ctx->getPet(target).shield_bank_.total();
    if (shield <= 0 || g_core->consume_shield(ctx, target, shield, nullptr) <= 0)
        return EffectResult::kOk;
    const auto result = g_core->apply_anomaly_checked(
        ctx, target, p[3], random_anomaly_duration(), owner, p[2], ChanceSource::Skill);
    if (!anomaly_triggered(result)) ctx->getPet(owner).shield_bank_.add(0, p[4], 2156, 0);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(479, effect_479_hp_cost_fixed);
SKILL_EFFECT(613, effect_613_seal_typed_attack);
SKILL_EFFECT(1191, effect_1191_self_all_stats_down);
SKILL_EFFECT(1865, effect_1865_self_random_anomaly);
SKILL_EFFECT(1984, effect_1984_attack_damage_reduce_window);
SKILL_EFFECT(1985, effect_1985_damage_amp_scales);
SKILL_EFFECT(1986, effect_1986_attach_fixed);
SKILL_EFFECT(1987, effect_1987_attach_percent);
SKILL_EFFECT(1988, effect_1988_random_anomalies_scales);
SKILL_EFFECT(1989, effect_1989_clear_shield_hood);
SKILL_EFFECT(1990, effect_1990_all_stats_down_scales);
SKILL_EFFECT(1991, effect_1991_all_stats_up_scales);
SKILL_EFFECT(1992, effect_1992_grant_three_scales);
SKILL_EFFECT(1993, effect_1993_window);
SKILL_EFFECT(1994, effect_1994_scales_preempt_lock);
SKILL_EFFECT(1996, effect_1996_red_scale);
SKILL_EFFECT(1997, effect_1997_yellow_scale);
SKILL_EFFECT(1998, effect_1998_blue_scale);
SKILL_EFFECT(1999, effect_1999_my_attack_null_vs_type);

 
SKILL_EFFECT(200, effect_200_boost_cond_anomaly);
SKILL_EFFECT(403, effect_403_spatk_speed_up);
SKILL_EFFECT(464, effect_464_predator_burn);
SKILL_EFFECT(746, effect_746_opp_heal_mirror_window);
SKILL_EFFECT(870, effect_870_drain_fixed);
SKILL_EFFECT(1055, effect_1055_clear_boosts_seal_attack);
CARRY_EFFECT(1072, track_1072);
SKILL_EFFECT(1072, effect_1072_growing_percent);
SKILL_EFFECT(1211, effect_1211_clear_both_shield);
SKILL_EFFECT(1388, effect_1388_hood_break_seal);
SKILL_EFFECT(1469, effect_1469_pink_amp_window);
SKILL_EFFECT(1510, effect_1510_switch_punish_window);
SKILL_EFFECT(1754, effect_1754_shield_break_bonus);
SKILL_EFFECT(1850, effect_1850_break_rounds_boost);
SKILL_EFFECT(1955, effect_1955_heal_off_field);
SKILL_EFFECT(2109, effect_2109_immune_then_clear);
SKILL_EFFECT(1192, effect_1192_feedback_drops);
SKILL_EFFECT(1447, effect_1447_hp_high_anomaly);
SKILL_EFFECT(1135, effect_1135_low_hp_full_heal_fixed);

 
SKILL_EFFECT(190, effect_190_hit_clear_boosts);
SKILL_EFFECT(406, effect_406_hit_heal_window);
SKILL_EFFECT(412, effect_412_pp_free_low_hp);
SKILL_EFFECT(1347, effect_1347_reverse_else_clear);
SKILL_EFFECT(1524, effect_1524_feedback_heal);
SKILL_EFFECT(1767, effect_1767_view_flip);
SKILL_EFFECT(2228, effect_2228_pink_reduce_window);
SKILL_EFFECT(2492, effect_2492_clear_banks_lock);
SKILL_EFFECT(2493, effect_2493_pp_restore_drain);
SKILL_EFFECT(2494, effect_2494_last_hit_rider);
SKILL_EFFECT(2495, effect_2495_no_hit_banks);
SKILL_EFFECT(2497, effect_2497_dispel_self);
SKILL_EFFECT(2156, effect_2156_clear_shield);
SKILL_EFFECT(2498, effect_2498_break_rounds_anomaly);

CARRY_EFFECT(2494, track_last_hit)
