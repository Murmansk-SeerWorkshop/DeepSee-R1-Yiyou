 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <algorithm>
#include <memory>
#include <vector>

namespace {

 
constexpr int k517AuditBase  = 1005170000;
constexpr int k574AuditBase  = 1005740000;
constexpr int k1625AuditBase = 1016250000;
constexpr int k2205AuditBase = 1022050000;

inline int key517(int owner, int slot)  { return k517AuditBase + owner * 16 + slot; }
inline int key574(int owner, int slot)  { return k574AuditBase + owner * 16 + slot; }
inline int key1625(int owner, int slot) { return k1625AuditBase + owner * 16 + slot; }
inline int key2205(int owner, int slot) { return k2205AuditBase + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
int k427_bucket_acting_side(const BattleContext* ctx) {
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

 
 
 
EffectResult effect_517_fear_scales_lost_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 517, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 517, args,
                     "517 布局=[owner,target,基础概率,步长,增量]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base_chance = args.int_args[2];
    const int step = args.int_args[3];
    const int up = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     517, args, "需要 owner/opp ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(base_chance > 0 && step > 0, 517, args, "需要 基础概率>0 且 步长>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key517(owner, 0), 0);
        set_storage_int_local(ctx, key517(owner, 1), 0);
        set_storage_int_local(ctx, key517(owner, 2), -1);
        return EffectResult::kOk;
    }
     
    const int max_hp = max_hp_of(ctx, owner);
    const int lost_pct = max_hp > 0 ? (max_hp - ctx->getPet(owner).hp) * 100 / max_hp : 0;
    const int chance =
        std::max(0, std::min(100, base_chance + (lost_pct / step) * up));
    set_storage_int_local(ctx, key517(owner, 0), chance);
    set_storage_int_local(ctx, key517(owner, 1), lost_pct);
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, static_cast<int>(AbnormalStatusId::Fear), random_anomaly_duration(),
        owner, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, key517(owner, 2), static_cast<int>(r));
    return EffectResult::kOk;
}

 
EffectResult k427_574_move_right_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 574, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 1, 574, args,
                     "574 tick 布局=[owner]");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    bool fast = storage_int_local(ctx, key574(owner, 0)) > 0;
    bool critical = storage_int_local(ctx, key574(owner, 6)) > 0;
    if ((!fast && !critical) || !used_skill_this_round(ctx, owner)) return EffectResult::kOk;
    if (fast) {
        ctx->ws.guaranteed_first[owner] = std::max(1, ctx->ws.guaranteed_first[owner]);
        ctx->ws.must_hit_grant[owner] = true;
    }
    if (critical) ctx->ws.must_crit[owner] = true;
    set_storage_int_local(ctx, key574(owner, 1), ctx->roundCount);
    set_storage_int_local(ctx, key574(owner, 3), 1);
    return EffectResult::kOk;
}

 
EffectResult k427_574_after_action_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 574, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 1, 574, args,
                     "574 tick 布局=[owner]");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || k427_bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
     
     
     
    const auto armed = ctx->plugin_storage.find(key574(owner, 1));
    if (armed == ctx->plugin_storage.end()
        || any_int_or(armed->second) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    set_storage_int_local(ctx, key574(owner, 1), -1);
    set_storage_int_local(ctx, key574(owner, 3), 0);
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int critical = storage_int_local(ctx, key574(owner, 6));
    if (critical > 0 && executed_skill_is_attack(ctx, owner) &&
        ctx->ws.skill_exec_result[owner] != SkillExecResult::SKILL_INVALID)
        set_storage_int_local(ctx, key574(owner, 6), critical - 1);
    const int charges = storage_int_local(ctx, key574(owner, 0));
    if (charges > 0) {
        set_storage_int_local(ctx, key574(owner, 0), charges - 1);
        set_storage_int_local(ctx, key574(owner, 5),
                              storage_int_local(ctx, key574(owner, 5), 0) + 1);
    }
    return EffectResult::kOk;
}

 
void k427_574_register_ticks(BattleContext* ctx, int owner) {
    {
        Effect e(574, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &k427_574_move_right_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT,
                                                     owner, -1, ctx->roundCount);
        ce->source_id_ = 574;
        ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
    }
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(574, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &k427_574_after_action_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, -1, ctx->roundCount);
        ce->source_id_ = 574;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

 
 
 
EffectResult effect_574_consume_hp_next_voucher(BattleContext* ctx,
                                                const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 574, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 574, args,
                     "574 零参布局=[owner,target]（引擎注入双方）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 574, args, "需要 owner ∈ {0,1}");
     
     
    if (storage_int_local(ctx, key574(owner, 2)) != 1) {
        set_storage_int_local(ctx, key574(owner, 2), 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (c && ev.actor == owner) {
                    k427_574_register_ticks(c, owner);
                }
            },
            WatcherScope::TEAM);
    }
    k427_574_register_ticks(ctx, owner);    
     
    const int charges = storage_int_local(ctx, key574(owner, 0), 0);
    set_storage_int_local(ctx, key574(owner, 0), charges + 1);
    set_storage_int_local(ctx, key574(owner, 6), storage_int_local(ctx, key574(owner, 6)) + 1);
     
     
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    self.hp = 0;
    set_storage_int_local(ctx, key574(owner, 4), 1);
    if (g_core && g_core->defeat_pet) {
        (void)g_core->defeat_pet(ctx, owner, slot, 1 - owner, DefeatCause::HP_CONSUME);
    }
    return EffectResult::kOk;
}

 
EffectResult k427_1625_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int threshold = a.int_args[2];
    const int chance = a.int_args[3];
    const int bonus = a.int_args[4];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    set_storage_int_local(c, key1625(owner, 0), threshold);
     
    const int final = c->resolvedDamage.final;
    set_storage_int_local(c, key1625(owner, 1), final);
    if (final <= threshold) {
        set_storage_int_local(c, key1625(owner, 2), -1);
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*c, 1625, 0, owner, owner, chance)) {
        set_storage_int_local(c, key1625(owner, 2), 0);
        return EffectResult::kOk;    
    }
    set_storage_int_local(c, key1625(owner, 2), 1);
    all_stats_up(c, owner, bonus);    
    set_storage_int_local(c, key1625(owner, 3), bonus);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1625_damage_high_stats_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1625, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1625, args,
                     "1625 布局=[owner,target,阈值,概率,增幅]");
    const int owner = args.int_args[0];
    const int chance = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1625, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1625, args, "需要 概率 ∈ [0,100]");
     
     
    const std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1625, 0, owner, -1, EffectArgs(payload), &k427_1625_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1625;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
void k427_2205_apply(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
     
     
    bool carried = false;
    ElfPet& pet = ctx->getPet(owner);
    for (Skills& s : pet.skills) {
        for (const auto& [eid, fn] : s.carryEffects) {
            (void)fn;
            if (eid == 2205) {
                carried = true;
                break;
            }
        }
        if (carried) {
            break;
        }
    }
    set_storage_int_local(ctx, key2205(owner, 2), carried ? 1 : 0);
    if (!carried) {
        ctx->ws.restraint_view[owner] = -1.0;    
        set_storage_int_local(ctx, key2205(owner, 0), 0);
        set_storage_int_local(ctx, key2205(owner, 1), 0);
        return;
    }
     
    bool in_anomaly = false;
    if (g_core && g_core->has_active_anomaly) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (g_core->has_active_anomaly(ctx, owner, id)) {
                in_anomaly = true;
                break;
            }
        }
    }
    set_storage_int_local(ctx, key2205(owner, 0), in_anomaly ? 1 : 0);
    if (!in_anomaly || !g_core || !g_core->restraint_multiplier) {
        ctx->ws.restraint_view[owner] = -1.0;    
        set_storage_int_local(ctx, key2205(owner, 1), 0);
        return;
    }
     
    const int self_elem[2] = {ctx->ws.view_elementalAttributes[owner][0],
                              ctx->ws.view_elementalAttributes[owner][1]};
    const int opp_elem[2] = {ctx->ws.view_elementalAttributes[1 - owner][0],
                             ctx->ws.view_elementalAttributes[1 - owner][1]};
    const double m_self_to_opp = g_core->restraint_multiplier(self_elem, opp_elem);
    const double m_opp_to_self = g_core->restraint_multiplier(opp_elem, self_elem);
    const double mx = std::max(m_self_to_opp, m_opp_to_self);
    ctx->ws.restraint_view[owner] = mx;    
    set_storage_int_local(ctx, key2205(owner, 1),
                          static_cast<int>(mx * 1000.0 + 0.5));
}

 
EffectResult effect_2205_restraint_max_when_anomaly(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2205, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2205, args,
                     "2205 零参布局=[owner,target]（引擎注入双方）");
    k427_2205_apply(ctx, args.int_args[0]);
    return EffectResult::kOk;
}

 
EffectResult k427_2205_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    k427_2205_apply(ctx, args.int_args[0]);
    return EffectResult::kOk;
}

 
void carry_2205_arm_restraint_tick(BattleContext* ctx, int owner, int skill_slot,
                                   int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    if (storage_int_local(ctx, key2205(owner, 3)) == 1) {
        return;    
    }
    set_storage_int_local(ctx, key2205(owner, 3), 1);
    for (const State st :
         {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
        Effect e(2205, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &k427_2205_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, -1, ctx->roundCount);
        ce->source_id_ = 2205;
        ce->scope_ = EffectScope::TEAM;    
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

}   

 
SKILL_EFFECT(517, effect_517_fear_scales_lost_hp)
SKILL_EFFECT(574, effect_574_consume_hp_next_voucher)
SKILL_EFFECT(1625, effect_1625_damage_high_stats_up)
SKILL_EFFECT(2205, effect_2205_restraint_max_when_anomaly)
CARRY_EFFECT(2205, carry_2205_arm_restraint_tick)

STATE_DISPLAY(1005740006,"传承必暴 P0","int")
STATE_DISPLAY(1005740022,"传承必暴 P1","int")
