#include <effects/ade_c1f66584_anomaly.h>
#include <entities/skills.h>
#include <numerical-calculation/calculation.h>    

#include <cstdlib>

#include <entities/elf-pet.h>

#include <algorithm>

#include <abnormal-system/abnormal-types.h>
#include <effects/effect_meta.h>
#include <effects/effect_unit_parser.h>
#include <effects/effect_unit_loader.h>
#include <effects/common_trait_effects.h>
#include <effects/trait_state.h>
#include <fsm/battleContext.h>
#include "../../resources/leichen_runtime.h"

namespace {

SkillType map_skill_type(int category) {
    switch (category) {
        case 1: return SkillType::Physical;
        case 2: return SkillType::Special;
        default: return SkillType::Attribute;
    }
}

EffectArgs build_effect_args_for_skill(const official_data::SkillEffectRecord& record) {
    std::vector<int> args;
    args.reserve(static_cast<std::size_t>(record.arg_count) + 2);
    args.push_back(0);
    args.push_back(1);
    args.insert(args.end(), record.args.begin(), record.args.end());
    return EffectArgs(std::move(args));
}

bool monster_has_skill(const official_data::MonsterRecord& monster, int skill_id) {
     
     
    if (std::find(monster.hidden_moves.begin(), monster.hidden_moves.end(), skill_id)
        != monster.hidden_moves.end()) {
        return true;
    }
    return std::any_of(
        monster.learnable_moves.begin(),
        monster.learnable_moves.end(),
        [skill_id](const official_data::LearnableMoveRecord& move) {
            return move.move_id == skill_id;
        }
    );
}

 
 
 
 
 
 
 
 
 
 
 
 
 

 
State effect_register_state(int effect_id) {
    switch (effect_id) {
        case 6:
        case 8:
            return State::BATTLE_FIRST_ATTACK_DAMAGE;
        case 2296:   
        case 1249:   
                     
            return State::BATTLE_FIRST_ATTACK_DAMAGE;
        case 1881:   
        case 1952:   
        case 1360:   
        case 972:    
        case 1805:   
        case 168:    
                     
                     
                     
                     
            return State::BATTLE_FIRST_ON_SKILL_HIT;
        case 2397:   
        case 865:    
                     
                     
            return State::BATTLE_AFTER_DEFEATING_OPPONENT;
         
        case 1485:
        case 935:    
        case 773:
        case 904:    
        case 1256:   
        case 101:    
        case 422:    
                     
        case 628:    
                     
        case 194:    
                     
        case 1029:   
                     
        case 1223:   
        case 458:    
                     
        case 1104:   
        case 665:    
                     
        case 947:    
                     
        case 1221:   
                     
        case 521:    
        case 1208:   
                     
        case 505:    
                     
         
        case 1709:   
        case 1128:   
        case 2252:   
        case 1960:   
        case 2105:   
        case 1306:   
        case 1307:   
        case 1308:   
        case 1382:   
                     
        case 820:    
        case 933:    
        case 2430:   
        case 2432:   
        case 2426:   
        case 1054:   
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        case 1019:   
        case 1820:   
        case 531:    
                     
        case 793:    
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
         
         
         
         
         
         
         
         
         
         
         
         
        case 2086:   
                     
        case 2087:   
        case 2088:   
                     
        case 2089:   
                     
        case 2090:   
                     
            return State::BATTLE_FIRST_EXTRA_ACTION;
        case 1218:   
                     
                     
        case 984:    
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        case 1323:   
                     
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        case 1533:   
                     
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        case 2440:   
                     
                     
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        case 2592:   
                     
                     
                     
                     
                     
                     
                     
                     
            return State::BATTLE_FIRST_AFTER_ACTION;
        default:
            return State::BATTLE_FIRST_SKILL_EFFECT;
    }
}

 
 
EffectResult effect_apply_base_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int priority = args.int_args[2];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += priority;
    return EffectResult::kOk;
}

 












SkillExecResult default_branch_for_effect(int effect_id) {
    switch (effect_id) {
        case 1803:   
        case 2006:
        case 2501:
        case 2126:   
        case 136:    
        case 72:     
                     
                     
                     
        case 2418:   
        case 1861:   
        case 2288:   
        case 1794:   
        case 2175:   
                     
        case 2593:   
                     
                     
                     
                     
                     
                     
        case 2570:   
                     
                     
                     
                     
                     
                     
            return SkillExecResult::SKILL_INVALID;
        case 2086:   
                     
                     
                     
                     
            return SkillExecResult::SKILL_INVALID;
         
         
         
         
         
         
         
         
        case 900001:
            return SkillExecResult::SKILL_INVALID;
         
         
         
         
         
        case 2087:
        case 2088:
        case 2089:
        case 2090:
            return SkillExecResult::INHERENT;
         
         
         
         
         
         
         
         
         
         
        default:
            return SkillExecResult::HIT;
    }
}

 
 
 
Skills::PenetrationFlags penetration_flags_for_effect(int effect_id) {
    Skills::PenetrationFlags flags;
    switch (effect_id) {
        case 697:   
            flags.ignore_damage_limit = true;
            flags.level = 1;
            break;
        case 699:   
            flags.ignore_attack_immunity = true;
            flags.level = 1;
            break;
        default:
            break;
    }
    return flags;
}

 
 
 
void materialize_attack_credential(BattleContext* ctx, int owner, const Skills& skill) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    BattleWorkspace::AttackCredential& cred = ctx->ws.attack_credential[owner];
    cred = BattleWorkspace::AttackCredential{};   
    cred.ignore_attack_immunity |= skill.penetration_flags.ignore_attack_immunity;
    cred.ignore_damage_limit |= skill.penetration_flags.ignore_damage_limit;
    cred.force_execute |= skill.penetration_flags.force_execute;
     
     
    if (leichen_awaken_active(ctx->getPet(owner), ctx->roundCount))
        cred.force_execute = true;
     
    if (ctx->getPet(owner).soulMark.id == 2553 && ctx->getPet(owner).on_stage_storage.count(572))
        cred.force_execute = true;
    cred.level = std::max(cred.level, skill.penetration_flags.level);
     
     
     
     
    const RuleCenter::PenetrationQuery pen =
        ctx->rule_center_.query_penetrate(owner, RuleCategory::PENETRATE_ATTACK, ctx->roundCount);
    if (pen.valid) {
        cred.ignore_attack_immunity |= pen.ignore_attack_immunity;
        cred.ignore_damage_limit |= pen.ignore_damage_limit;
        cred.level = std::max(cred.level, pen.level);
    }
     
    if (ctx->force_execute_on_pp0[owner] && skill.pp == 0) {
        cred.force_execute = true;
    }
     
     
     
    cred.must_hit = skill.must_hit                   
                 || ctx->ws.must_hit_grant[owner]    
                 || cred.force_execute;              
     
     
    cred.accuracy_fix_100 = ctx->ws.accuracy_fix_grant[owner];
    cred.valid = cred.ignore_attack_immunity || cred.ignore_damage_limit || cred.force_execute;
}

 
 
EffectResult effect_run_parsed_unit(BattleContext* ctx, const EffectArgs& args) {
    execute_parsed_skill_unit(ctx, args,  false);
    return EffectResult::kOk;
}

 
 
EffectResult effect_run_parsed_unit_unconditional(BattleContext* ctx, const EffectArgs& args) {
    execute_parsed_skill_unit(ctx, args,  true);
    return EffectResult::kOk;
}

}  

bool Skills::is_base_priority_effect(const Effect& effect) noexcept {
    return effect.logic == &effect_apply_base_priority;
}

bool Skills::is_parsed_unit_effect(const Effect& effect) noexcept {
    const auto& parsed = effect.args.parsed_unit;
    return (effect.logic == &effect_run_parsed_unit ||
            effect.logic == &effect_run_parsed_unit_unconditional) &&
           !effect.args.extra && parsed.program && parsed.program->unit_at(parsed.root_index);
}

 
const std::vector<int>& kernel_penetration_effect_ids() {
    static const std::vector<int> ids = {697, 699};
    return ids;
}

Skills::Skills(int id, const official_data::MonsterRecord& monster,
               std::vector<EffectParamOverride> arg_overrides,
               const DisabledEffects& disabled)
    : id(id),
      arg_overrides_(std::move(arg_overrides)),
      disabled_(disabled) {
    if (id <= 0) {
        throw std::runtime_error("invalid skill id: " + std::to_string(id));
    }
    if (!monster_has_skill(monster, id)) {
        throw std::runtime_error(
            "skill " + std::to_string(id) + " does not belong to pet " +
            std::to_string(monster.id) + " (" + monster.name + ")"
        );
    }
    if (!loadSkills()) {
        throw std::runtime_error("Failed to load skill with id: " + std::to_string(id));
    }
}

 
 
 
 
void Skills::apply_arg_overrides() {
    if (arg_overrides_.empty()) {
        return;
    }
    for (const EffectParamOverride& ov : arg_overrides_) {
        bool hit = false;
        for (official_data::SkillEffectRecord& rec : rawEffectRecords) {
            if (rec.effect_id != ov.effect_id) {
                continue;
            }
            hit = true;
            if (ov.arg_index < 0) {
                throw std::runtime_error(
                    "effect param override: negative arg index on effect " +
                    std::to_string(ov.effect_id));
            }
            if (static_cast<std::size_t>(ov.arg_index) >= rec.args.size()) {
                rec.args.resize(static_cast<std::size_t>(ov.arg_index) + 1, 0);
            }
            rec.args[static_cast<std::size_t>(ov.arg_index)] = ov.value;
        }
        if (!hit) {
            throw std::runtime_error(
                "effect param override: skill " + std::to_string(id) + " has no effect " +
                std::to_string(ov.effect_id));
        }
    }
}

bool Skills::loadSkills() {
    auto& store = official_data::OfficialDataStore::instance();
    if (!store.ready()) {
        if (!store.initialize()) {
            return false;
        }
    }

    const std::optional<official_data::SkillRecord> record = store.repository().load_skill(id);
    if (!record) {
        return false;
    }

    name = record->name;
    type = map_skill_type(record->category);
    power = record->power;
    accuracy = record->accuracy;
    must_hit = record->must_hit != 0;
    priority = record->priority;
    maxPP = record->max_pp;
    pp = record->max_pp;
     
     
     
     
    critical_strike_rate = static_cast<float>(
        record->crit_rate == 0 && type != SkillType::Attribute ? 1 : record->crit_rate) * 100.0f / 16.0f;
    element[0] = record->type_id;
    element[1] = 0;
    rawEffectRecords = record->effects;
     
     
    if (!disabled_.skill_effects.empty()) {
        rawEffectRecords.erase(
            std::remove_if(
                rawEffectRecords.begin(), rawEffectRecords.end(),
                [this](const official_data::SkillEffectRecord& rec) {
                    return std::find(disabled_.skill_effects.begin(),
                                     disabled_.skill_effects.end(),
                                     rec.effect_id) != disabled_.skill_effects.end();
                }
            ),
            rawEffectRecords.end()
        );
    }
     
     
    apply_arg_overrides();
    effectBranches.clear();
    selection_effects_.clear();
    parsed_program_.reset();
     
     
     
    carryEffects.clear();
     
     
     
    usabilityEffects.clear();
    for (const auto& effect_record : rawEffectRecords) {
        if (CarryEffectFn carry_fn =
                EffectFactory::getInstance().find_carry_effect(effect_record.effect_id)) {
            carryEffects.emplace_back(effect_record.effect_id, carry_fn);
        }
    }
     
     
     
     
     
    if (!store.repository().load_combo_rules()) {
        throw std::runtime_error(
            "Skills::loadSkills: custom_skill_combo_rules 装载失败（缺 j4 迁移补丁或规则行非法，"
            "部署须绑定 tools/db_patches/j4/1608_combo_rules.sql）: "
            + store.repository().last_error());
    }
     
     
     
     
     
     
    if (!store.repository().load_selection_routes()) {
        throw std::runtime_error(
            "Skills::loadSkills: custom_skill_selection_routes 装载失败（缺迁移补丁或路由行非法，"
            "部署须绑定 tools/db_patches/j4/selection_routes_29.sql）: "
            + store.repository().last_error());
    }
     
     
    combo_min = 1;
    combo_max = 1;

    std::vector<EffectUnit> units;
    const auto add_parsed_node = [this](const official_data::SkillEffectRecord& rec, int root_index) {
        EffectArgs args(build_effect_args_for_skill(rec).owned_int_args);
        args.parsed_unit.root_index = root_index;
         
        Effect effect(rec.effect_id, 0, 0, 0, std::move(args), &effect_run_parsed_unit);
        add_effect_node(default_branch_for_effect(rec.effect_id),
                        SkillEffectNode(std::move(effect), effect_register_state(rec.effect_id)));
    };
    for (const auto& effect_record : rawEffectRecords) {
         
         
         
         
         
         
        if (const official_data::ComboRuleRecord* rule =
                store.repository().find_combo_rule(effect_record.effect_id)) {
            const auto& a = effect_record.args;
            const std::size_t hi = static_cast<std::size_t>(rule->max_arg_index);
             
             
            if (a.size() <= hi) {
                throw std::runtime_error(
                    "Skills::loadSkills: 连击规则 effect "
                    + std::to_string(effect_record.effect_id) + " 声明下标越界（max_arg_index="
                    + std::to_string(rule->max_arg_index) + "，实际切片 " + std::to_string(a.size())
                    + "）——检查 j4 补丁与官方数据的 arg_count 一致性");
            }
            const int lo = std::max(1, a[static_cast<std::size_t>(rule->min_arg_index)]);
            const int up = std::max(1, a[hi]);
            combo_min = std::min(lo, up);
            combo_max = std::max(lo, up);
        }
         
         
         
         
         
         
         
         
         
        if (effect_record.effect_id == 2313) {
            penetration_flags.ignore_attack_immunity = true;
            penetration_flags.level = std::max(penetration_flags.level, 1);
        }
        const EffectMeta* meta = EffectMetaCatalog::instance().find(effect_record.effect_id);
        if (meta && meta->category == EffectCategory::Penetration) {
            const PenetrationFlags pf = penetration_flags_for_effect(effect_record.effect_id);
            if (pf.ignore_attack_immunity || pf.ignore_damage_limit || pf.force_execute
                || pf.level > 0) {
                penetration_flags.ignore_attack_immunity |= pf.ignore_attack_immunity;
                penetration_flags.ignore_damage_limit |= pf.ignore_damage_limit;
                penetration_flags.level = std::max(penetration_flags.level, pf.level);
                continue;
            }
        }
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
         
        if (const official_data::SelectionRouteRecord* route =
                store.repository().find_selection_route(effect_record.effect_id);
            route || effect_record.effect_id == 1544 || effect_record.effect_id == 1547 ||
            effect_record.effect_id == 1002 || effect_record.effect_id == 714 ||
            effect_record.effect_id == 1070 || effect_record.effect_id == 2020 ||
            effect_record.effect_id == 2079 || effect_record.effect_id == 2273 ||
            effect_record.effect_id == 1251) {
             
            EffectArgs sel_args = build_effect_args_for_skill(effect_record);
            if (route && route->arg_adapter == official_data::kSelectionRouteAdapterStaticElements) {
                 
                 
                 
                if (effect_record.arg_count != 0) {
                    throw std::runtime_error(
                        "Skills::loadSkills: 选择期路由 effect "
                        + std::to_string(effect_record.effect_id)
                        + " 声明 skill_static_elements 但切片非零（arg_count="
                        + std::to_string(effect_record.arg_count)
                        + "）——检查 j4 补丁与官方数据的 arg_count 一致性");
                }
                if (sel_args.owned_int_args.size() < 4) {
                    sel_args.owned_int_args.resize(4, 0);
                }
                sel_args.owned_int_args[2] = element[0];
                sel_args.owned_int_args[3] = element[1];
                sel_args.refresh_views();
            }
             
            Effect sel = clone_effect(effect_record.effect_id, std::move(sel_args));
            if (!sel.logic) {
                if (!EffectFactory::getInstance().registered_effect_ids().empty()) {
                     
                     
                     
                    throw std::runtime_error(
                        "Skills::loadSkills: 选择期路由 effect "
                        + std::to_string(effect_record.effect_id)
                        + " clone 无实现（插件注册表非空但未注册该 id——检查路由行"
                          "与插件注册一致性）");
                }
                 
                 
                continue;
            }
            selection_effects_.push_back(
                SkillEffectNode(std::move(sel), State::BATTLE_FIRST_MOVE_RIGHT));
             
            if (effect_record.effect_id != 714 && effect_record.effect_id != 2273) continue;
        }
         
        if (effect_record.effect_id == 1538) continue;
         
         
         
         
         
        auto& repository = store.repository();
        const auto custom_ovr = repository.load_custom_override(effect_record.effect_id);
        const auto custom_prog = repository.load_custom_program(effect_record.effect_id, this->id);
        (void)custom_ovr;   
        if (custom_prog) {
             
            const int unit_idx =
                load_effect_unit_from_json(custom_prog->unit_json, effect_record.args, units);
            if (unit_idx >= 0) {
                add_parsed_node(effect_record, unit_idx);
            }
             
            continue;
        }
         
         
         
        EffectArgs effect_args = build_effect_args_for_skill(effect_record);
        if (effect_record.effect_id == 9) {
            if (effect_args.owned_int_args.size() < 5) {
                effect_args.owned_int_args.resize(5, 0);
            }
            effect_args.owned_int_args[4] = id;
            effect_args.refresh_views();
        }
        Effect effect = clone_effect(effect_record.effect_id, std::move(effect_args));
        if (!effect.logic) {
             
             
            const int unit_idx = parse_effect_unit(effect_record.info, effect_record.args, units);
            if (unit_idx >= 0) {
                add_parsed_node(effect_record, unit_idx);
            }
            continue;
        }
        auto when = effect_register_state(effect_record.effect_id);
         
         
        if (effect_record.effect_id == 1054 && effect_record.args.size() == 1 &&
            effect_record.args.front() == static_cast<int>(AbnormalStatusId::Submission)) {
            when = State::BATTLE_FIRST_SKILL_EFFECT;
        }
         
         
        if (effect_record.effect_id == 1221) {
            bool after = false;
            for (const auto& next : rawEffectRecords) {
                if (&next == &effect_record) after = true;
                if (after && next.effect_id == 547) {
                    when = State::BATTLE_FIRST_SKILL_EFFECT;
                    break;
                }
            }
        }
        add_effect_node(default_branch_for_effect(effect_record.effect_id),
                        SkillEffectNode(std::move(effect), when));
    }

    if (!units.empty()) {
        parsed_program_ = std::make_shared<const ParsedEffectProgram>(units);
        for (auto& [result, nodes] : effectBranches) {
            for (auto& node : nodes) {
                auto& parsed = node.effect.args.parsed_unit;
                if (node.effect.logic == &effect_run_parsed_unit && parsed.root_index >= 0) {
                    parsed.program = parsed_program_;
                }
            }
        }
    }

     
     
     
     
     
     
     
    Effect base_priority_effect(0, 0, 0, -1, EffectArgs(std::vector<int>{0, 1, priority}),
                                &effect_apply_base_priority);
    selection_effects_.push_back(
        SkillEffectNode(std::move(base_priority_effect), State::BATTLE_FIRST_MOVE_RIGHT)
    );
    return true;
}

bool Skills::skill_usable(const BattleContext* ctx, int owner) const {
    if (is_locked) {
        return false;
    }

    if (pp == -1) {
        return true;
    }

    if (pp > 0) {
        return true;
    }

    if (pp < 0) {
        return false;
    }

     
    if (ctx && owner >= 0 && owner <= 1 && ctx->ignore_pp[owner]) {
        return true;
    }

    bool hasIgnorePPEffect = false;
    bool hasForceRespectPPEffect = false;
    for (const auto& entry : usabilityEffects) {
        if (!entry.active) {
            continue;
        }
        if (entry.type == SkillUsabilityEffectType::IgnorePP) {
            hasIgnorePPEffect = true;
        } else if (entry.type == SkillUsabilityEffectType::ForceRespectPP) {
            hasForceRespectPPEffect = true;
        }
    }

    return hasIgnorePPEffect && !hasForceRespectPPEffect;
}

SkillSelectionResult Skills::query_selectable(const BattleContext* ctx, int owner) const {
    if (is_locked) {
        return SkillSelectionResult::LOCKED;
    }
    if (pp == 0) {
         
        if (ctx && owner >= 0 && owner <= 1 && ctx->ignore_pp[owner]) {
            return SkillSelectionResult::SELECTABLE;
        }
        bool hasIgnorePPEffect = false;
        bool hasForceRespectPPEffect = false;
        for (const auto& entry : usabilityEffects) {
            if (!entry.active) {
                continue;
            }
            if (entry.type == SkillUsabilityEffectType::IgnorePP) {
                hasIgnorePPEffect = true;
            } else if (entry.type == SkillUsabilityEffectType::ForceRespectPP) {
                hasForceRespectPPEffect = true;
            }
        }
        return (hasIgnorePPEffect && !hasForceRespectPPEffect)
            ? SkillSelectionResult::SELECTABLE
            : SkillSelectionResult::PP_EMPTY;
    }
    if (pp < 0) {
        return SkillSelectionResult::LOCKED;
    }
    return SkillSelectionResult::SELECTABLE;
}

int Skills::roll_combo_count(BattleContext& ctx, int owner) const {
    if (combo_max <= combo_min) return std::max(1, combo_min);
    return ctx.choose_legacy_range(combo_min, combo_max,
        engine_chance(EngineChanceRule::ComboCount, id, owner, 1 - owner), ChanceSingleton::SkipDraw);
}

void Skills::on_selected(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    if (std::getenv("SEL_DBG")) {
        std::fprintf(stderr, "[sel] o=%d skill=%d nodes=%zu state=%d\n", owner, id,
                     selection_effects_.size(), static_cast<int>(ctx->currentState));
    }
     
     
    for (const SkillEffectNode& node : selection_effects_) {
        Effect effect = node.effect;
        if (!effect.logic) {
            continue;
        }
         
        if (effect.args.owned_int_args.size() >= 2) {
            effect.args.owned_int_args[0] = owner;
            effect.args.owned_int_args[1] = 1 - owner;
            effect.args.refresh_views();
        }
         
        const int left_round = effect.left_round;
        const int duration = (left_round < 0) ? -1 : (left_round == 0 ? 1 : left_round);
        auto ce = std::make_unique<ContinuousEffect>(
            effect, State::BATTLE_FIRST_MOVE_RIGHT, owner, duration, ctx->roundCount
        );
        ce->source_id_ = id;   
         
        ce->once_ = left_round < 0;
        ctx->registerEffect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce), EffectContainer::Skill);
    }
}

SkillUsageResult Skills::query_usage(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return SkillUsageResult::MISS;
    }

     
    materialize_attack_credential(ctx, owner, *this);
    const BattleWorkspace::AttackCredential& cred = ctx->ws.attack_credential[owner];
    const bool is_attribute = (type == SkillType::Attribute);
    ctx->crit_happened[owner] = false;    

     
     
    if (ctx->getPet(1 - owner).soulMark.id == 2492) {
        auto normalized = [](const int (&types)[2]) {
            auto [a,b] = ElementalAttributes::componentsOf(types[0]);
            if (types[1] != 0) b = types[1];
            return std::pair{std::min(a,b), std::max(a,b)};
        };
        ctx->ws.nonnative_immune_armed[1 - owner] = !is_attribute &&
            normalized(ctx->ws.skill_element_view[owner]) != normalized(ctx->ws.view_elementalAttributes[owner]);
    }

     
     
     
     
    bool blind_hit_invalid = false;
    if (!cred.force_execute) {
        if (!is_attribute && ade_c1f66584::anomaly_effect(ctx, owner, static_cast<int>(AbnormalStatusId::Blind))
            && !ctx->roll_legacy_gate(1, 2, engine_chance(EngineChanceRule::Blinded, 0, owner, owner),
                                      ChanceSingleton::ConsumeDraw)) {
            if (!cred.must_hit) {
                ctx->rule_center_.notify(ctx, owner, is_attribute, this->power,
                                         cred.ignore_attack_immunity, ctx->roundCount);
                return SkillUsageResult::MISS;
            }
            blind_hit_invalid = true;
        }
        if (!cred.must_hit) {
             
             
             
             
             
            const bool attr_must_miss = is_attribute && ctx->ws.attribute_must_miss[1 - owner];
             
             
             
            int accuracy = this->accuracy;
             
             
             
            if (cred.accuracy_fix_100) {
                accuracy = 100;
            }
            if (const std::optional<EffectiveTrait> p =
                    ctx->effective_common_trait(owner, TraitKind::Precision)) {
                accuracy = checked_pct_mul(accuracy, p->args[0], "skills 精准特性");
            }
            if (const std::optional<EffectiveTrait> e =
                    ctx->effective_common_trait(1 - owner, TraitKind::Evasion)) {
                accuracy = checked_pct_mul(accuracy, -e->args[0], "skills 回避特性");
            }
             
             
             
             
             
             
             
             
             
            {
                const int hit_level = ctx->ws.view_levels[owner][kAbilityLevelIndexHit]
                                    + ctx->ws.hit_level_extra[owner];
                if (hit_level != 0) {
                    accuracy = accuracy * hit_level_accuracy_pct(hit_level) / 100;
                }
            }
             
             
             
            if (ctx->ws.hit_rate_mod[owner] != 1.0f) {
                accuracy = static_cast<int>(accuracy * ctx->ws.hit_rate_mod[owner]);
            }
             
             
             
             
             
             
            if (!is_attribute) {
                 
                 
                if (ctx->ws.hit_rate_mod_attack[owner] != 1.0f) {
                    accuracy = static_cast<int>(accuracy * ctx->ws.hit_rate_mod_attack[owner]);
                }
                if (ade_c1f66584::anomaly_effect(ctx,
                        owner, static_cast<int>(AbnormalStatusId::Confusion))) {
                    accuracy = accuracy * 20 / 100;
                }
                if (ade_c1f66584::anomaly_effect(ctx,
                        owner, static_cast<int>(AbnormalStatusId::Flammable))) {
                    accuracy = accuracy * 70 / 100;
                }
            }
            const float dodge_chance = ctx->ws.dodge_rate[1 - owner];
             
            const int hit_chance = cred.accuracy_fix_100
                ? accuracy
                 
                : (!is_attribute && dodge_chance >= 1.0f) ? 0
                : accuracy - static_cast<int>(dodge_chance * 100);
             
             
            bool void_miss = false;
            if (!is_attribute) {
                if (const std::optional<EffectiveTrait> v =
                        ctx->effective_common_trait(1 - owner, TraitKind::VoidDodge)) {
                    void_miss = trait_proc_roll(*v, *ctx, 1 - owner, owner);    
                }
            }
            if (attr_must_miss || void_miss || !ctx->roll_legacy_gate(hit_chance, 100,
                    engine_chance(EngineChanceRule::Accuracy, 0, owner, 1 - owner), ChanceSingleton::ConsumeDraw)) {
                 
                 
                ctx->rule_center_.notify(ctx, owner, is_attribute, this->power,
                                         cred.ignore_attack_immunity, ctx->roundCount);
                return SkillUsageResult::MISS;
            }
        }
    }

     
     
     
     
     
     
     
     
     
     
    if (!is_attribute) {
         
         
         
        float rate = critical_strike_rate * ctx->ws.crit_rate_mod[owner];
         
         
        rate += ctx->ws.crit_rate_add[owner];
         
         
         
        bool crit_second_roll = false;
        if (const std::optional<EffectiveTrait> h =
                ctx->effective_common_trait(owner, TraitKind::CritBoost)) {
            if (h->args[0] <= 1) {
                rate += 6.25f;    
            } else {
                crit_second_roll = ctx->roll_legacy_gate(h->args[0] * 10, 10000,
                    engine_chance(EngineChanceRule::CriticalHit, 1, owner, 1 - owner), ChanceSingleton::ConsumeDraw);
            }
        }
        ctx->crit_happened[owner] = ctx->ws.must_crit[owner] || crit_second_roll
            || rate >= 100.0f
            || (rate > 0.0f && ctx->roll_legacy_gate(static_cast<int>(rate * 100.0f), 10000,
                engine_chance(EngineChanceRule::CriticalHit, 0, owner, 1 - owner), ChanceSingleton::ConsumeDraw));
         
         
         
         
        if (ctx->crit_happened[owner]) {
            const int charges_key = 990238000 + owner;
            if (ctx->plugin_storage.count(charges_key)) {
                const int left = std::any_cast<int>(ctx->plugin_storage[charges_key]);
                if (left > 0) {
                    ctx->plugin_storage[charges_key] = left - 1;
                     
                    ctx->ws.attack_credential[owner].force_execute = true;
                }
            }
        }
    }

     
     
     
     
     
     
     
     
    const SkillInvalidNotifyResult nr = ctx->rule_center_.notify(
        ctx, owner, is_attribute, this->power, cred.ignore_attack_immunity, ctx->roundCount,
         
         
         
         
         
        [ctx, owner](int source_effect_id, int source_owner, int grant_id, bool blocked) {
            BattleEvent ev{EventType::EVENT_SKILL_ARMOR_RESOLVED, source_owner, owner, source_effect_id};
            ev.grant_id = grant_id;
            ev.blocked = blocked;
            ctx->event_center_.emit(ev);
        });

     
     
     
     
     
     
    if (cred.force_execute) {
        if (nr != SkillInvalidNotifyResult::NONE) {
            ctx->ws.skill_power_view[owner] = 0;
        }
        return SkillUsageResult::OK;
    }
    if (nr == SkillInvalidNotifyResult::INVALID) {
         
         
        const int sleep = static_cast<int>(AbnormalStatusId::Sleep);
        if (!is_attribute && ctx->has_active_abnormal_status(1 - owner, sleep)) {
            ctx->set_abnormal_status_end_round(1 - owner, sleep, 0);
        }
        return SkillUsageResult::SEALED;       
    }
    if (nr == SkillInvalidNotifyResult::HIT_INVALID) {
        return SkillUsageResult::HIT_INVALID;  
    }

     
     
     
     
     
     
     
     
     
    if (!cred.force_execute) {
         
         
         
        if (ade_c1f66584::anomaly_effect(ctx, owner, static_cast<int>(AbnormalStatusId::Silence))
            && ctx->executing_skill_slot(owner) == kFifthSkillSlot) {
            return SkillUsageResult::SEALED;
        }
         
         
        if (is_attribute
            && ade_c1f66584::anomaly_effect(ctx, owner, static_cast<int>(AbnormalStatusId::Distraction))
            && ctx->roll_legacy_gate(50, 100,
                engine_chance(EngineChanceRule::Distraction, 0, owner, owner), ChanceSingleton::ConsumeDraw)) {
            return SkillUsageResult::SEALED;
        }

    }

     
     
     
     
     
     
    if (!cred.force_execute) {
        const std::optional<int> mode = ctx->rule_center_.consume_hit_invalid(1 - owner, is_attribute, ctx->roundCount);
        if (mode.has_value()) {
            ctx->ws.hit_invalid_detected[owner] = true;
             
            ctx->ws.hit_invalid_mode[owner] = blind_hit_invalid ? static_cast<int>(HitInvalidMode::kFullNull) : *mode;
            return SkillUsageResult::HIT_INVALID;
        }
    }

     
     
     
     
     
     
     
     
    if (!cred.force_execute) {
        if (!is_attribute && ctx->rule_center_.is_attack_nullified(owner, ctx->roundCount,  true)) {
            ctx->ws.hit_invalid_detected[owner] = true;
            ctx->ws.hit_invalid_mode[owner] = static_cast<int>(HitInvalidMode::kFullNull);
            return SkillUsageResult::HIT_INVALID;
        }
    }

     
    if (blind_hit_invalid) {
        ctx->ws.hit_invalid_detected[owner] = true;
        ctx->ws.hit_invalid_mode[owner] = static_cast<int>(HitInvalidMode::kFullNull);
        return SkillUsageResult::HIT_INVALID;
    }

    return SkillUsageResult::OK;
}

Effect Skills::clone_effect(int effectId, EffectArgs args) const {
    return EffectFactory::getInstance().getEffect(effectId, std::move(args));
}

void Skills::add_effect_node(SkillExecResult result, SkillEffectNode node) {
    effectBranches[result].push_back(std::move(node));
}

 
 
 
 
 
 
 
 

namespace {

SkillResolutionFlags resolution_flags_for(SkillExecResult result) {
    switch (result) {
        case SkillExecResult::HIT:
            return SkillResolutionFlags{true, true};
        case SkillExecResult::SKILL_INVALID:
            return SkillResolutionFlags{true, false};
        case SkillExecResult::EFFECT_INVALID:
            return SkillResolutionFlags{false, true};
        default:
            return SkillResolutionFlags{};
    }
}

int first_mover_id(const BattleContext* ctx) {
    if (!ctx) {
        return 0;
    }
    if (ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2) {
        return 1;
    }
    return 0;
}

State state_for_owner(State state, int owner, const BattleContext* ctx) {
    const bool owner_is_first = owner == first_mover_id(ctx);
    if (owner_is_first) {
        return state;
    }

    switch (state) {
        case State::BATTLE_FIRST_ON_SKILL_HIT:
            return State::BATTLE_SECOND_ON_SKILL_HIT;
        case State::BATTLE_FIRST_SKILL_EFFECT:
            return State::BATTLE_SECOND_SKILL_EFFECT;
        case State::BATTLE_FIRST_ATTACK_DAMAGE:
            return State::BATTLE_SECOND_ATTACK_DAMAGE;
        case State::BATTLE_FIRST_AFTER_ACTION:
            return State::BATTLE_SECOND_AFTER_ACTION;
        case State::BATTLE_FIRST_ACTION_END:
            return State::BATTLE_SECOND_ACTION_END;
        case State::BATTLE_FIRST_AFTER_ACTION_END:
            return State::BATTLE_SECOND_AFTER_ACTION_END;
         
         
         
        case State::BATTLE_FIRST_EXTRA_ACTION:
            return State::BATTLE_SECOND_EXTRA_ACTION;
        default:
            return state;
    }
}

void bind_participants(Effect& effect, int owner) {
    if (effect.args.owned_int_args.size() < 2) {
        return;
    }
    effect.args.owned_int_args[0] = owner;
    effect.args.owned_int_args[1] = 1 - owner;
    effect.args.refresh_views();
}

 









int duration_for_effect(int left_round) {
    if (left_round < 0) return -1;
    if (left_round == 0) return 1;
    return left_round;
}

}  

 
 
 
 
 
std::pair<SkillExecResult, SkillResolutionFlags> Skills::execute(BattleContext* ctx, int owner, State trigger_state) {
    (void)trigger_state;
    if (!ctx || owner < 0 || owner > 1) {
        return {SkillExecResult::SKILL_INVALID, resolution_flags_for(SkillExecResult::SKILL_INVALID)};
    }

     
     
     
     
    {
        BattleEvent used_ev{EventType::EVENT_SKILL_USED, owner, ctx->opponent(owner)};
        used_ev.used_attribute = (type == SkillType::Attribute);
        used_ev.skill_id = id;
        used_ev.skill_name = name;
        ctx->event_center_.emit(used_ev);
    }

     
    const SkillUsageResult usage = query_usage(ctx, owner);
    if (usage == SkillUsageResult::MISS || usage == SkillUsageResult::SEALED) {
        const SkillResolutionFlags flags = resolution_flags_for(SkillExecResult::SKILL_INVALID);
        BattleEvent invalid{EventType::EVENT_SKILL_INVALID, owner, ctx->opponent(owner)};
         
        invalid.blocked = usage == SkillUsageResult::SEALED;
        invalid.skill_id = id;
        ctx->event_center_.emit(invalid);
        register_branch(ctx, owner, SkillExecResult::SKILL_INVALID, flags, usage);
         
        register_branch(ctx, owner, SkillExecResult::INHERENT, flags, usage);
        return {SkillExecResult::SKILL_INVALID, flags};
    }
     
     
     
     
     
     
    if (type != SkillType::Attribute) {
        ctx->consume_penetration_grants_after_attack(owner);
        ctx->consume_attack_boosts(owner, BattleContext::BoostConsumption::OnDeclaration);
    }

     
     
     
     
     
     
    if (usage == SkillUsageResult::HIT_INVALID) {
         
        if (ctx->ws.hit_invalid_detected[owner]
            && static_cast<HitInvalidMode>(ctx->ws.hit_invalid_mode[owner]) == HitInvalidMode::kFullNull) {
            ctx->ws.hit_invalid_zero_damage[owner] = true;
        }
        const SkillResolutionFlags flags = resolution_flags_for(SkillExecResult::HIT);
        register_branch(ctx, owner, SkillExecResult::HIT, flags, usage);
         
         
        register_branch(ctx, owner, SkillExecResult::INHERENT, flags, usage);
        ctx->event_center_.emit(BattleEvent{EventType::EVENT_HIT, owner, ctx->opponent(owner)});
        return {SkillExecResult::HIT, flags};
    }

    const SkillResolutionFlags flags = resolution_flags_for(SkillExecResult::HIT);
    register_branch(ctx, owner, SkillExecResult::HIT, flags, usage);
    register_branch(ctx, owner, SkillExecResult::INHERENT, flags, usage);

     
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_HIT, owner, ctx->opponent(owner)});

    return {SkillExecResult::HIT, flags};
}

void Skills::register_branch(BattleContext* ctx, int owner, SkillExecResult result,
                             const SkillResolutionFlags& flags, SkillUsageResult usage) {
    const bool filter_hit_invalid = usage == SkillUsageResult::HIT_INVALID;
    if (!flags.registerSkillEffects) {
        return;
    }

    auto it = effectBranches.find(result);
    if (it == effectBranches.end()) return;

    for (const SkillEffectNode& node : it->second) {
         
        if (usage == SkillUsageResult::MISS && node.effect.id == 2126) continue;
        Effect effect = node.effect;
        bind_participants(effect, owner);
        if (!effect.logic) continue;
         
        if (effect.id == 2284 && ctx->find_pet_with_soulmark(1-owner,2553) >= 0)
            continue;
         
        if (filter_hit_invalid) {
            const EffectMeta* meta = EffectMetaCatalog::instance().find(effect.id);
            if (meta && meta->nullify.hit_effect_invalidatable) {
                continue;
            }
        }
         
         
         
        const auto& parsed = effect.args.parsed_unit;
        if (effect.logic == &effect_run_parsed_unit && !effect.args.extra &&
            parsed_program_ && parsed.program == parsed_program_) {
            const auto* unit = parsed_program_->unit_at(parsed.root_index);
            if (unit && unit_admission_grants(ctx, owner, id, parsed.root_index,
                                              static_cast<int>(unit->condition))) {
                effect.logic = &effect_run_parsed_unit_unconditional;
            }
        }

         
        if (effect.id == 1619) {
            if (!filter_hit_invalid) effect.logic(ctx, effect.args);
            continue;
        }
        const State register_state = state_for_owner(node.registerState, owner, ctx);
         
        const int duration = duration_for_effect(effect.left_round);
         
         
         
         
         
         
        const EffectMeta* win_meta = EffectMetaCatalog::instance().find(effect.id);
        const EffectWindowKind window_kind = win_meta ? win_meta->window : EffectWindowKind::InRounds;
        const int start_round = effect.left_round > 0
            ? ctx->round_effect_start_round(owner, duration, window_kind)
            : ctx->roundCount;

        ctx->registerEffect(
            register_state,
            owner,
            std::make_unique<ContinuousEffect>(
                effect,
                register_state,
                owner,
                duration,
                ctx->roundCount
            )
        );
    }
}

