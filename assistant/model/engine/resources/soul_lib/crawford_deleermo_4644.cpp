 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../crawford_runtime.h"
#include "fix51e_shield.h"

namespace {

 
 
constexpr int kMark = 2231;
constexpr int kFifthSkillId = 37358;    
constexpr int kParalysis = static_cast<int>(AbnormalStatusId::Paralysis);
constexpr int kElectric = 5;            
constexpr int kMechanical = 6;          
constexpr int kDeleermoShield = 300;    
constexpr int kShieldSlotPct = 10;      
constexpr int kExcitedPct = 15;         

 
 
bool chose_skill_this_round(const BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->roundChoice[side][0] == 1;
}

 
bool selected_skill_is_attack(BattleContext* ctx, int side) {
    if (!chose_skill_this_round(ctx, side)) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(side).skills.size())) {
        return false;
    }
    return ctx->getPet(side).skills[static_cast<std::size_t>(idx)].type != SkillType::Attribute;
}

 
bool host_on_stage(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const int slot = ctx->on_stage[side];
    return slot >= 0 && ctx->seerRobot[side].elfPets[slot].soulMark.id == kMark;
}

 
 
 
bool blocked_by_control(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (id == static_cast<int>(AbnormalStatusId::Fanaticism)) {
            continue;
        }
        if (g_core->has_active_anomaly(ctx, side, id)
            && is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            return true;
        }
    }
    return false;
}

 
int grab_reduce_slot(BattleContext* ctx, int side, int pct) {
    int(&slots)[4] = ctx->ws.damage_reduce_add[side];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            return i;
        }
    }
    return -1;
}

 
EffectResult crawford_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !host_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    CrawfordRuntime& rt = crawford_rt(ctx->getPet(side));
    rt.snapshot_count = crawford_count_constructs(crawford_constructs(ctx->getPet(side)));
    rt.excited_snapshot = rt.snapshot_count >= 2;
    if (rt.excited_snapshot) {
         
        ctx->ws.damage_add_pct[side] += static_cast<float>(kExcitedPct * rt.snapshot_count);
    } else {
         
        grab_reduce_slot(ctx, side, kShieldSlotPct * (4 - rt.snapshot_count));
        rt.pp_restore_pending = true;
    }
    return EffectResult::kOk;
}

 
EffectResult crawford_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !host_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    CrawfordRuntime& rt = crawford_rt(ctx->getPet(side));
    if (rt.excited_snapshot && selected_skill_is_attack(ctx, side)) {
        ctx->ws.preemptive_level[side] += 1;
    }
     
    if (chose_skill_this_round(ctx, side)) {
        const int idx = ctx->roundChoice[side][1];
        if (idx >= 0 && idx < static_cast<int>(ctx->getPet(side).skills.size())
            && ctx->getPet(side).skills[static_cast<std::size_t>(idx)].id == kFifthSkillId) {
            const int count =
                crawford_count_constructs(crawford_constructs(ctx->getPet(side)));
            if (count < 2) {
                ctx->ws.preemptive_level[side] -= 1;
            }
        }
    }
    return EffectResult::kOk;
}

 
EffectResult crawford_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !host_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[side][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(side).skills.size())
        || ctx->getPet(side).skills[static_cast<std::size_t>(idx)].id != kFifthSkillId) {
        return EffectResult::kOk;
    }
    const int count =
        crawford_count_constructs(crawford_constructs(ctx->getPet(side)));
    if (count < 2) {
        return EffectResult::kOk;    
    }
    CrawfordRuntime& rt = crawford_rt(ctx->getPet(side));
    if (rt.view_clamped) {
        return EffectResult::kOk;
    }
    rt.view_clamped = true;
    for (int i = 0; i < 6; ++i) {
        rt.clamped_self[i] = ctx->ws.view_levels[side][i];
        rt.clamped_opp[i] = ctx->ws.view_levels[1 - side][i];
        ctx->ws.view_levels[side][i] = rt.clamped_self[i] < 0 ? 0 : rt.clamped_self[i];
        ctx->ws.view_levels[1 - side][i] =
            rt.clamped_opp[i] > 0 ? 0 : rt.clamped_opp[i];
    }
    return EffectResult::kOk;
}

 
EffectResult crawford_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    CrawfordRuntime& rt = crawford_rt(ctx->getPet(side));
    if (!rt.view_clamped) {
        return EffectResult::kOk;
    }
    rt.view_clamped = false;
    for (int i = 0; i < 6; ++i) {
        ctx->ws.view_levels[side][i] = rt.clamped_self[i];
        ctx->ws.view_levels[1 - side][i] = rt.clamped_opp[i];
    }
    return EffectResult::kOk;
}

EffectResult crawford_extra_first(BattleContext*, const EffectArgs&);

 
EffectResult crawford_action_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !host_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
     
    if (!chose_skill_this_round(ctx, side) || ctx->getPet(side).hp <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->cannot_act_round[side]) {
         
         
        const bool second = ctx->is_second_mover(side);
        const State timing = second ? State::BATTLE_ROUND_END : State::BATTLE_FIRST_EXTRA_ACTION;
        Effect effect(kMark, 0, side, -1, EffectArgs(std::vector<int>{side}), &crawford_extra_first);
        auto ce = std::make_unique<ContinuousEffect>(effect, timing, side, -1, ctx->roundCount);
        ce->once_ = true;
        ce->source_id_ = kMark;
        ce->scope_ = EffectScope::ON_STAGE;
        if (second) {
            ctx->register_soulmark_effect(timing, side, std::move(ce));
        } else {
            ctx->passive_effects.register_effect(timing, side, std::move(ce), ctx->round_effect_valid_id[side]);
        }
    } else if (blocked_by_control(ctx, side)) {
        ctx->declare_extra_action(side);
    }
    return EffectResult::kOk;
}

 
 
 
void deleermo_act(BattleContext* ctx, int side) {
    if (!host_on_stage(ctx, side) || ctx->getPet(side).hp <= 0) {
        return;
    }
    const int count =
        crawford_count_constructs(crawford_constructs(ctx->getPet(side)));
    ElfPet& opp = ctx->seerRobot[1 - side].elfPets[ctx->on_stage[1 - side]];
    if (count >= 2) {
         
         
        if (!g_core || !g_core->deal_attribute_damage) {
            return;
        }
         
         
         
        const int candidates[3][2] = {{kElectric, 0}, {kMechanical, 0}, {kElectric, kMechanical}};
        double best_mult = -1.0;
        int best_elem[2] = {kElectric, 0};
        for (const auto& cand : candidates) {
            const double m = g_core->restraint_multiplier
                                 ? g_core->restraint_multiplier(cand,
                                                                ctx->ws.view_elementalAttributes[1 - side])
                                 : 1.0;
            if (m > best_mult) {
                best_mult = m;
                best_elem[0] = cand[0];
                best_elem[1] = cand[1];
            }
        }
        g_core->deal_attribute_damage(ctx, 1 - side,  300, best_elem, side);
        (void)opp;
        return;
    }
     
    if (g_core && g_core->apply_anomaly && opp.hp > 0) {
        g_core->apply_anomaly(ctx, 1 - side, kParalysis,  -1, side);
    }
    ctx->getPet(side).shield_bank_.add(ShieldBank::kSoulShieldPriority, kDeleermoShield,
                                        kMark,  0);
     
    soul_shield::expire_on_leave(ctx, side, kMark);
}

EffectResult crawford_extra_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    deleermo_act(ctx, side);
    return EffectResult::kOk;
}

EffectResult crawford_extra_second(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    deleermo_act(ctx, side);
    return EffectResult::kOk;
}

 
EffectResult crawford_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !host_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    CrawfordRuntime& rt = crawford_rt(ctx->getPet(side));
    if (!rt.pp_restore_pending || rt.excited_snapshot) {
        return EffectResult::kOk;
    }
    rt.pp_restore_pending = false;
    ElfPet& host = ctx->getPet(side);
    for (Skills& s : host.skills) {
        if (s.type == SkillType::Attribute) {
            continue;    
        }
        if (s.pp >= 0 && s.pp < s.maxPP) {
            s.pp += 1;
        }
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMark,
             {SoulMarkNodeRef(State::BATTLE_ROUND_START, &crawford_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &crawford_move_right,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &crawford_skill_effect,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &crawford_skill_effect,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &crawford_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &crawford_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_ACTION_START, &crawford_action_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_ACTION_START, &crawford_action_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_EXTRA_ACTION, &crawford_extra_first,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_EXTRA_ACTION, &crawford_extra_second,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &crawford_round_end,
                               false,  false, SoulScope::STAGE)});
