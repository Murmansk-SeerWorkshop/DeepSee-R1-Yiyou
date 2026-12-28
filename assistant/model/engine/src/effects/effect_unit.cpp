#include <effects/effect_unit.h>

#include <stdexcept>

#include <fsm/battleContext.h>

ParsedEffectProgram::ParsedEffectProgram(const std::vector<EffectUnit>& units)
    : units_(units) {
    for (std::size_t index = 0; index < units_.size(); ++index) {
        const EffectUnit& unit = units_[index];
         
        for (int child : {unit.on_success, unit.on_immune, unit.on_blocked, unit.on_other}) {
            if (child != -1 && (child < 0 || static_cast<std::size_t>(child) <= index
                                || static_cast<std::size_t>(child) >= units_.size())) {
                throw std::invalid_argument("ParsedEffectProgram: invalid branch index");
            }
        }
    }
}

namespace {

 
 
 
 
 
 
bool roll_chance(BattleContext* ctx, const EffectArgs& args, int chance_value, int chance_arg,
                 int actor, int target, bool is_anomaly, BinaryChancePoint* site) {
    int percent = -1;
    if (chance_value >= 0) {
        percent = chance_value;
    } else if (chance_arg >= 0 && args.int_args && chance_arg < args.int_count) {
        percent = args.int_args[chance_arg];
    }
    if (percent < 0) {
        return true;   
    }
    if (is_anomaly && target >= 0) {
        percent = ctx->rewrite_anomaly_chance(target, actor, percent,
                                              ChanceSource::Skill);
    }
    if (!site) return ctx->sample_percent(percent);
    site->actor = actor;
    site->target = target;
    return ctx->roll_binary_percent(percent, *site);
}

 
int resolve_actor(const EffectArgs& args, const EffectUnit& unit) {
    if (args.int_args && args.int_count >= 1
        && (args.int_args[0] == 0 || args.int_args[0] == 1)) {
        return args.int_args[0];
    }
    return unit.actor;
}

 
int resolve_target(int actor, const EffectUnit& unit) {
    return unit.target == 1 ? 1 - actor : actor;
}

 
inline bool is_first_side_state(State s) {
    const int v = static_cast<int>(s);
    return v >= static_cast<int>(State::BATTLE_FIRST_ACTION_START)
        && v <= static_cast<int>(State::BATTLE_FIRST_MOVER_DEATH);
}
inline bool is_second_side_state(State s) {
    const int v = static_cast<int>(s);
    return v >= static_cast<int>(State::BATTLE_SECOND_ACTION_START)
        && v <= static_cast<int>(State::BATTLE_SECOND_MOVER_DEATH);
}

 
bool condition_holds(BattleContext* ctx, const EffectArgs& args, const EffectUnit& unit) {
    switch (unit.condition) {
        case UnitCondition::None:
            return true;
        case UnitCondition::SameElement: {
            const int actor = resolve_actor(args, unit);
            const int target = resolve_target(actor, unit);
            return ctx->getPet(actor).elementalAttributes[0]
                == ctx->getPet(target).elementalAttributes[0];
        }
        case UnitCondition::FirstMove:
            return is_first_side_state(ctx->currentState);
        case UnitCondition::SecondMove:
            return is_second_side_state(ctx->currentState);
        case UnitCondition::TargetNoAnomaly:
        case UnitCondition::TargetHasAnomaly: {
            const int actor = resolve_actor(args, unit);
            const int target = resolve_target(actor, unit);
             
             
             
             
             
            for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
                if (ctx->has_active_abnormal_status(target, id)) {
                    return unit.condition == UnitCondition::TargetHasAnomaly;
                }
            }
            return unit.condition == UnitCondition::TargetNoAnomaly;
        }
        case UnitCondition::TargetHpBelow: {
            const int actor = resolve_actor(args, unit);
            const int target = resolve_target(actor, unit);
            return ctx->getPet(target).hp < unit.condition_param;
        }
    }
    return true;
}

 
BranchKey anomaly_result_to_branch(ApplyAnomalyResult result) {
    switch (result) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
            return BranchKey::Success;
        case ApplyAnomalyResult::TARGET_IMMUNE:
            return BranchKey::Immune;
        case ApplyAnomalyResult::BLOCKED_BY_EFFECT:
            return BranchKey::Blocked;
        case ApplyAnomalyResult::TARGET_DEFEATED:
            return BranchKey::TargetDefeated;
        case ApplyAnomalyResult::ROLL_FAILED:
             
             
             
            return BranchKey::Never;
        default:
            return BranchKey::Invalid;
    }
}

BranchKey stat_change_result_to_branch(StatChangeResult result) {
    switch (result) {
        case StatChangeResult::SUCCESS:
            return BranchKey::Success;
        case StatChangeResult::AT_CAP:
            return BranchKey::AtCap;
        default:
            return BranchKey::Invalid;
    }
}

BranchKey heal_result_to_branch(HealResult result) {
    switch (result) {
        case HealResult::SUCCESS:
            return BranchKey::Success;
        default:
            return BranchKey::Invalid;
    }
}

BranchKey fixed_damage_result_to_branch(FixedDamageResult result) {
    switch (result) {
        case FixedDamageResult::SUCCESS:
            return BranchKey::Success;
        case FixedDamageResult::TARGET_DEFEATED:
            return BranchKey::TargetDefeated;
        default:
            return BranchKey::Invalid;
    }
}

 
BranchKey pp_reduce_result_to_branch(PpReduceResult result) {
    return result == PpReduceResult::SUCCESS ? BranchKey::Success : BranchKey::Invalid;
}
BranchKey remove_round_effects_result_to_branch(RemoveRoundEffectsResult result) {
    switch (result) {
        case RemoveRoundEffectsResult::SUCCESS: return BranchKey::Success;
        case RemoveRoundEffectsResult::IMMUNE:  return BranchKey::Immune;
        default:                                 return BranchKey::Blocked;
    }
}
BranchKey drain_hp_result_to_branch(DrainHpResult result) {
    switch (result) {
        case DrainHpResult::SUCCESS:          return BranchKey::Success;
        case DrainHpResult::TARGET_DEFEATED:  return BranchKey::TargetDefeated;
        default:                              return BranchKey::Invalid;
    }
}
 
 
 
 
BranchKey hp_zero_result_to_branch(HpZeroResult result) {
    switch (result) {
        case HpZeroResult::EXECUTED:           return BranchKey::Success;
        case HpZeroResult::CONVERTED:          return BranchKey::Blocked;    
        case HpZeroResult::TARGET_DOWN:        return BranchKey::TargetDefeated;
        default:                               return BranchKey::Invalid;
    }
}

 
BranchKey run_primitive(BattleContext* ctx, const EffectArgs& args, const EffectUnit& unit) {
    const int actor = resolve_actor(args, unit);
    const int target = resolve_target(actor, unit);
    switch (unit.primary_tag) {
        case PrimitiveTag::Anomaly:
            return anomaly_result_to_branch(
                apply_anomaly(ctx, target, unit.param0, unit.param1, actor));
        case PrimitiveTag::StatChange:
            return stat_change_result_to_branch(
                stat_change(ctx, target, unit.param0, unit.param1));
        case PrimitiveTag::Heal:
            return heal_result_to_branch(heal(ctx, target, unit.param0));
        case PrimitiveTag::FixedDamage:
            return fixed_damage_result_to_branch(fixed_damage(ctx, target, unit.param0));
        case PrimitiveTag::PpReduce:
            return pp_reduce_result_to_branch(pp_reduce(ctx, target, unit.param0));
        case PrimitiveTag::RemoveRoundEffects:
            return remove_round_effects_result_to_branch(remove_round_effects(ctx, target));
        case PrimitiveTag::DrainHp:
            return drain_hp_result_to_branch(drain_hp(ctx, actor, target, unit.param0));
        case PrimitiveTag::Kill:
            return hp_zero_result_to_branch(force_hp_to_zero(ctx, target, actor));
        case PrimitiveTag::PowerBoost:
             
            ctx->ws.skill_power_view[actor] += unit.param0;
            return BranchKey::Success;
    }
    return BranchKey::Invalid;
}

 
 
BranchKey execute_effect_unit_impl(BattleContext* ctx, const EffectArgs& args,
                                   const ParsedEffectProgram& program, int index,
                                   bool skip_condition, BinaryChancePoint* site = nullptr) {
    const EffectUnit* node = program.unit_at(index);
    if (!ctx || !node) {
        return BranchKey::Invalid;
    }
    const EffectUnit& unit = *node;
    const auto descend = [&](int child, BinaryChanceEdge edge) {
        if (site) site->path.push_back(edge);
        return execute_effect_unit_impl(ctx, args, program, child,  false, site);
    };
     
    if (!skip_condition && !condition_holds(ctx, args, unit)) {
        return unit.on_other != -1 ? descend(unit.on_other, BinaryChanceEdge::ConditionFailed)
                                   : BranchKey::Never;
    }
     
    const bool is_anomaly = unit.primary_tag == PrimitiveTag::Anomaly;
    const int actor = (is_anomaly || site) ? resolve_actor(args, unit) : -1;
    const int target = (is_anomaly || site) ? resolve_target(actor, unit) : -1;
    if (site) site->unit_index = index;
    if (!roll_chance(ctx, args, unit.chance_value, unit.chance_arg, actor, target, is_anomaly, site)) {
        return unit.on_other != -1 ? descend(unit.on_other, BinaryChanceEdge::RollFailed)
                                   : BranchKey::Never;
    }
     
    const BranchKey key = run_primitive(ctx, args, unit);
    switch (key) {
        case BranchKey::Success:
            return unit.on_success != -1 ? descend(unit.on_success, BinaryChanceEdge::Success) : key;
        case BranchKey::Immune:
            return unit.on_immune != -1 ? descend(unit.on_immune, BinaryChanceEdge::Immune) : key;
        case BranchKey::Blocked:
            return unit.on_blocked != -1 ? descend(unit.on_blocked, BinaryChanceEdge::Blocked) : key;
        default:
            return unit.on_other != -1 ? descend(unit.on_other, BinaryChanceEdge::Other) : key;
    }
}

}   

BranchKey execute_effect_unit(BattleContext* ctx, const EffectArgs& args,
                              const ParsedEffectProgram& program, int root_index) {
    return execute_effect_unit_impl(ctx, args, program, root_index,  false);
}

BranchKey execute_effect_unit_unconditional(BattleContext* ctx, const EffectArgs& args,
                                            const ParsedEffectProgram& program, int root_index) {
    return execute_effect_unit_impl(ctx, args, program, root_index,  true);
}

void execute_parsed_skill_unit(BattleContext* ctx, const EffectArgs& args, bool skip_root_condition) {
    const auto& ref = args.parsed_unit;
    if (!ctx || args.extra || !ref.program) return;
    if (!ctx->binary_chance_replay) {
        execute_effect_unit_impl(ctx, args, *ref.program, ref.root_index, skip_root_condition);
        return;
    }
    BinaryChancePoint site;
    site.program = ref.program;
    site.arguments = args.owned_int_args;
    site.root_index = ref.root_index;
    site.skip_root_condition = skip_root_condition;
    execute_effect_unit_impl(ctx, args, *ref.program, ref.root_index, skip_root_condition, &site);
}

 
 
 
 
namespace {
std::vector<UnitAdmissionFn>& unit_admission_hooks() {
    static std::vector<UnitAdmissionFn> hooks;
    return hooks;
}
}   

void add_unit_admission(UnitAdmissionFn fn) {
    if (fn) {
        unit_admission_hooks().push_back(fn);
    }
}

bool unit_admission_grants(BattleContext* ctx, int owner, int skill_id, int unit_index,
                           int condition) {
    for (UnitAdmissionFn fn : unit_admission_hooks()) {
        if (fn && fn(ctx, owner, skill_id, unit_index, condition)) {
            return true;    
        }
    }
    return false;
}
