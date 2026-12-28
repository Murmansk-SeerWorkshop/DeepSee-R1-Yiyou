#include <utility>
#include <functional>
struct BattleWorkspace;
 
thread_local std::function<void(int,const BattleWorkspace&,int)> observe_speed;
#include <effects/ade_c1f66584_anomaly.h>
#include "../../resources/moves_lib/sv_fa59785b_flower.cpp"
#include <effects/ade_c96f4dff_round_start.h>
#include <fsm/battleFsm.h>
#include <fsm/battleContext.h>
#include <fsm/switch_rules.h>
#include <fsm/state_snapshot.h>
#include <fsm/iControlBlock.h>
#include <effects/continuousEffect.h>
#include <effects/burn_perception.h>
#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>
#include <algorithm>
#include <limits>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <mutex>
#include <map>
#include <sstream>
#include <stdexcept>

namespace {

 
thread_local BattleContext* g_snapshot_ctx = nullptr;
struct SnapshotScope {
    BattleContext* previous;
    explicit SnapshotScope(BattleContext* ctx) : previous(g_snapshot_ctx) { g_snapshot_ctx = ctx; }
    ~SnapshotScope() { g_snapshot_ctx = previous; }
};

std::string ts_now() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &t);    
#else
    localtime_r(&t, &tmv);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmv, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void log_battle_line(const std::string& level, const std::string& msg) {
    std::ostringstream line;
    line << "[" << ts_now() << "] [" << level << "] [battle] " << msg << '\n';
    const std::string text = line.str();
     
     
    static std::mutex log_mutex;
    std::lock_guard<std::mutex> lock(log_mutex);
    std::cout.rdbuf()->sputn(text.data(), static_cast<std::streamsize>(text.size()));
    std::cout.rdbuf()->pubsync();
}

int resolve_first_mover_id(const BattleContext* ctx) {
    if (ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2) {
        return 1;
    }
    return 0;
}

int resolve_second_mover_id(const BattleContext* ctx) {
    return 1 - resolve_first_mover_id(ctx);
}

bool field_has_on_stage_death(const BattleContext* ctx) {
    if (!ctx) {
        return false;
    }
    return ctx->seerRobot[0].elfPets[ctx->on_stage[0]].hp <= 0
        || ctx->seerRobot[1].elfPets[ctx->on_stage[1]].hp <= 0;
}

 
void evaluate_battle_end(BattleContext* ctx);

 
 
void protect_mutual_ko(BattleContext* ctx, int survivor) {
    const int victim = 1 - survivor;
    const int a = ctx->on_stage[survivor], b = ctx->on_stage[victim];
    if (a < 0 || a >= 6 || b < 0 || b >= 6 ||
        ctx->pet_death_notified[survivor][a] || ctx->pet_death_notified[victim][b] ||
        ctx->is_vanished(survivor, a) || ctx->is_vanished(victim, b)) return;
    if (ctx->getPet(survivor).hp <= 0 && ctx->getPet(victim).hp <= 0)
        ctx->getPet(survivor).hp = 1;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void funnel_on_stage_deaths(BattleContext* ctx, DefeatCause cause) {
    if (!ctx) {
        return;
    }
     
     
    if (cause == DefeatCause::DAMAGE && ctx->ws.first_to_exhaust_foe >= 0) {
        protect_mutual_ko(ctx, ctx->currentState == State::BATTLE_SECOND_MOVER_DEATH
                                  ? resolve_second_mover_id(ctx) : resolve_first_mover_id(ctx));
    }
    for (int pass = 0; pass < 8; ++pass) {
        bool asked = false;
        for (int side = 0; side < 2; ++side) {
            const int slot = ctx->on_stage[side];
            if (slot < 0 || slot >= 6) {
                continue;
            }
            if (ctx->seerRobot[side].elfPets[slot].hp > 0) {
                continue;
            }
            if (ctx->pet_death_notified[side][slot]) {
                continue;    
            }
            const int actor = ctx->last_damage_actor[side][slot];
            defeat_pet(ctx, side, slot, (actor >= 0 && actor <= 1) ? actor : -1, cause);
            asked = true;
        }
        if (!asked) {
            break;
        }
    }
     
     
     
     
     
    evaluate_battle_end(ctx);
}

 
 
 
 
 
void evaluate_battle_end(BattleContext* ctx) {
    if (!ctx || ctx->finish_flag) {
        return;
    }
    for (int side = 0; side < 2; ++side) {
        const int slot = ctx->on_stage[side];
        if (slot < 0 || slot >= 6) {
            continue;
        }
        const bool down = ctx->pet_death_notified[side][slot] || ctx->is_vanished(side, slot);
        if (!down) {
            continue;    
        }
        bool has_alive = false;
        for (int i = 0; i < 6; ++i) {
            if (ctx->seerRobot[side].elfPets[i].hp > 0) {
                has_alive = true;
                break;
            }
        }
        if (!has_alive) {
            ctx->finish_battle();
            return;
        }
    }
}

bool has_blocking_control_status(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }

    for (int status_id = 0; status_id <= kOfficialAbnormalStatusMaxId; ++status_id) {
        if (!ctx->has_active_abnormal_status(robot_id, status_id)) {
            continue;
        }
         
         
        if (status_id == static_cast<int>(AbnormalStatusId::ParasitizeOpponent)) continue;
        if (!is_control_abnormal_status(static_cast<AbnormalStatusId>(status_id))) {
            continue;
        }
         
         
         
        if (status_id == static_cast<int>(AbnormalStatusId::Fanaticism)) {
            continue;
        }
        return true;
    }

     
     
     
     
    if (ctx->has_active_abnormal_status(robot_id,
            static_cast<int>(AbnormalStatusId::Fanaticism))
        && ctx->opponent_is_faith_target(robot_id)) {
        return true;
    }
    return false;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void anomaly_on_attack_hit_hook(BattleContext* ctx, int mover) {
    if (!ctx || mover < 0 || mover > 1) {
        return;
    }
    if (ctx->ws.skill_exec_result[mover] == SkillExecResult::SKILL_INVALID) {
        return;    
    }
    if (ctx->ws.skill_type_view[mover] == static_cast<int>(SkillType::Attribute)) {
        return;    
    }
    const int victim = 1 - mover;
    ElfPet& victim_pet = ctx->getPet(victim);
    if (victim_pet.hp <= 0) {
        return;
    }

     
    if (ctx->has_active_abnormal_status(victim,
            static_cast<int>(AbnormalStatusId::Sleep))) {
        ctx->set_abnormal_status_end_round(victim,
            static_cast<int>(AbnormalStatusId::Sleep), 0);
    }

     
    constexpr int kElementFire = 3;
    if (!ade_c1f66584::anomaly_effect(ctx, victim,
            static_cast<int>(AbnormalStatusId::Flammable))) {
        return;
    }
    const int e0 = ctx->ws.skill_element_view[mover][0];
    const int e1 = ctx->ws.skill_element_view[mover][1];
    if (e0 != kElementFire && e1 != kElementFire) {
        return;
    }
    constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);
    constexpr int kFlammable = static_cast<int>(AbnormalStatusId::Flammable);
     
    ctx->set_abnormal_status_end_round(victim, kBurn, ctx->get_abnormal_status_end_round(victim, kFlammable));
    ctx->set_abnormal_status_end_round(victim, kFlammable, 0);        
     
     
     
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_ANOMALY_APPLIED, mover, victim});
}

bool is_skill_action(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }
    return ctx->roundChoice[robot_id][0] == static_cast<int>(BattleFsm::ActionType::SELECT_SKILL);
}

 
 
 
 
 
 
 
 
 
 
void overclock_restore_selected_pp(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    if (!ctx->has_active_abnormal_status(side,
            static_cast<int>(AbnormalStatusId::Overclock))) {
        return;
    }
    if (!is_skill_action(ctx, side)) {
        return;    
    }
    const int slot = ctx->roundChoice[side][1];
    if (slot < 0 || slot >= 5) {
        return;
    }
    Skills& sk = ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills[slot];
    if (sk.pp >= 0 && sk.maxPP >= 0) {    
        sk.pp = sk.maxPP;
    }
}


int resolve_selected_skill_index(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return -1;
    }
    if (!is_skill_action(ctx, robot_id)) {
        return -1;
    }
    const int skill_index = ctx->roundChoice[robot_id][1];
    return (skill_index >= 0 && skill_index < 5) ? skill_index : -1;
}

 
 
 
 
Skills* resolve_replacement_skill(BattleContext* ctx, int robot_id) {
    const SkillReplaceSource* carriers[2] = {&ctx->pending_skill_replacement[robot_id],
                                             &ctx->ws.skill_effect_source[robot_id]};
    for (const SkillReplaceSource* src : carriers) {
        if (src->active && src->slot < -1 && src->slot != std::numeric_limits<int>::min()
            && src->source_owner >= 0 && src->source_owner <= 1) {
            static thread_local std::map<int, Skills> templates;
            const int id = -src->slot;
            return &templates.try_emplace(id, id).first->second;
        }
        if (src->active && src->slot >= 0 && src->slot < 5 && src->source_owner >= 0
            && src->source_owner <= 1) {
             
            const int party_slot = src->party_slot < 0 ? ctx->on_stage[src->source_owner] : src->party_slot;
            if (party_slot >= 6) continue;
            ElfPet& source_pet = ctx->seerRobot[src->source_owner].elfPets[party_slot];
            return &source_pet.skills[src->slot];
        }
    }
    return nullptr;
}

 
 
 
 
 
 
 
 
 
 
 
Skills* resolve_executing_skill(BattleContext* ctx, int robot_id) {
    const int chosen = resolve_selected_skill_index(ctx, robot_id);
    if (chosen < 0) {
        return nullptr;
    }
    if (Skills* replacement = resolve_replacement_skill(ctx, robot_id)) {
        return replacement;
    }
    ElfPet& pet = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]];
    return &pet.skills[chosen];
}

bool should_skip_action_flow(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return true;
    }
    if (!is_skill_action(ctx, robot_id)) {
        return true;   
                       
                       
    }
    if (ctx->cannot_act_round[robot_id]) {
        return true;   
    }
    if (ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]].hp <= 0) {
        return true;
    }
    return has_blocking_control_status(ctx, robot_id);
}

void write_skill_resolution(BattleContext* ctx,
                            int robot_id,
                            SkillExecResult result,
                            const SkillResolutionFlags& flags) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return;
    }
    ctx->ws.skill_exec_result[robot_id] = result;
    ctx->ws.skill_resolution_flags[robot_id] = flags;
    ctx->ws.skill_resolution_ready[robot_id] = true;
}

bool should_consume_skill_pp(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }
    if (ctx->ws.skill_pp_cost_consumed[robot_id]) {
        return false;
    }
    if (!ctx->ws.skill_resolution_ready[robot_id]) {
        return false;
    }
    return resolve_selected_skill_index(ctx, robot_id) >= 0;
}

int consume_selected_skill_pp(BattleContext* ctx, int robot_id) {
    if (!should_consume_skill_pp(ctx, robot_id)) {
        return 0;
    }

     
     
    const auto& source = ctx->ws.skill_effect_source[robot_id];
    const int skill_index = source.active && source.source_owner == robot_id &&
        source.party_slot == ctx->on_stage[robot_id] && source.slot >= 0 && source.slot < 5
        ? source.slot : resolve_selected_skill_index(ctx, robot_id);
    if (skill_index < 0) {
        return 0;
    }

    Skills& skill = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]].skills[skill_index];
    ctx->ws.skill_pp_cost_consumed[robot_id] = true;

    if (skill.pp == -1) {
        return 0;
    }

     
     
    if (ctx->pp_reverse[robot_id]) {
        const int original = skill.pp;
        skill.pp = skill.maxPP - original;
        if (skill.pp < 0) {
            skill.pp = 0;
        }
        return skill.pp - original;   
    }

    const int pp_cost = std::max(0, ctx->ws.skill_pp_cost_multiplier[robot_id]) *
                        ctx->ws.round_pp_multiplier[robot_id];
    if (pp_cost <= 0 || skill.pp <= 0) {
        return 0;
    }

    const int consumed = std::min(skill.pp, pp_cost);
    skill.pp -= consumed;
    return consumed;
}

void resolve_skill_execution(BattleContext* ctx, int robot_id, State trigger_state, bool copied=false) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return;
    }

    const int skill_index = resolve_selected_skill_index(ctx, robot_id);
    if (skill_index < 0) {
        write_skill_resolution(ctx, robot_id, SkillExecResult::SKILL_INVALID, SkillResolutionFlags{false, false});
        return;
    }

     
     
     
    Skills* executing = resolve_executing_skill(ctx, robot_id);
    if (!executing) {
        write_skill_resolution(ctx, robot_id, SkillExecResult::SKILL_INVALID, SkillResolutionFlags{false, false});
        return;
    }
    Skills& skill = *executing;
     
     
     
     
     
     
     
    if (!copied) ++ctx->skill_use_seq[robot_id];
     
     
     
     
    {
        int base_power = skill.power;
        double rest = 0.0;
        if (skill.type != SkillType::Attribute && is_burn_effective(ctx, robot_id)) {
             
             
             
             
             
            rest = base_power % 2 / 2.0;
            base_power = base_power / 2;
        }
        ctx->ws.skill_power_view[robot_id].materialize(base_power, rest);
    }
     
     
    ctx->ws.combo_view[robot_id].materialize(skill.roll_combo_count(*ctx, robot_id));
     
     
     
    if (ctx->ws.skill_element_grant_valid[robot_id]) {
        ctx->ws.skill_element_view[robot_id][0] = ctx->ws.skill_element_grant[robot_id][0];
        ctx->ws.skill_element_view[robot_id][1] = ctx->ws.skill_element_grant[robot_id][1];
    } else {
        ctx->ws.skill_element_view[robot_id][0] = skill.element[0];
        ctx->ws.skill_element_view[robot_id][1] = skill.element[1];
    }
     
     
    ctx->ws.skill_type_view[robot_id] = static_cast<int>(skill.type);
    const bool already_replaced = ctx->ws.skill_effect_source[robot_id].active;
    const auto [result, flags] = skill.execute(ctx, robot_id, trigger_state);
    if (!copied && !already_replaced && ctx->ws.skill_effect_source[robot_id].active) {
         
        ctx->pending_skill_replacement[robot_id] = SkillReplaceSource{};
        resolve_skill_execution(ctx, robot_id, trigger_state, true);
        return;
    }
    write_skill_resolution(ctx, robot_id, result, flags);
     
     
     
    ctx->ws.skill_power_view[robot_id].consume();
    ctx->ws.combo_view[robot_id].consume();
     
     
     
     
    const auto& pending = ctx->pending_skill_replacement[robot_id];
    if (pending.active && pending.slot < -1) ctx->ws.skill_effect_source[robot_id] = pending;
    ctx->pending_skill_replacement[robot_id] = SkillReplaceSource{};
}

 
void keep_hit_levels(BattleContext* ctx) {
    ctx->ws.hit_purge = {};
    std::fill_n(&ctx->ws.hit_levels_after[0][0], 12, std::numeric_limits<int>::min());   
    ctx->ws.hit_levels_set = true;
}

void clear_damage_snapshot(DamageSnapshot& snapshot) {
    snapshot = DamageSnapshot{};
}

void sync_workspace_from_on_stage(BattleContext* ctx) {
    if (!ctx) {
        return;
    }

    for (int robot_id = 0; robot_id < 2; ++robot_id) {
        const ElfPet& pet = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]];
        ctx->ws.battle_attrs[robot_id] = pet.numericalProperties;
         
         
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            ctx->ws.view_levels[robot_id][i] = ctx->ability_levels[robot_id][i];
        }
         
         
        if (ctx->elf_element_view_bound_slot[robot_id] != ctx->on_stage[robot_id]) {
            std::copy(std::begin(pet.elementalAttributes), std::end(pet.elementalAttributes),
                      std::begin(ctx->elf_element_view[robot_id]));
            ctx->elf_element_view_bound_slot[robot_id] = ctx->on_stage[robot_id];
        }
        std::copy(std::begin(ctx->elf_element_view[robot_id]), std::end(ctx->elf_element_view[robot_id]),
                  std::begin(ctx->ws.view_elementalAttributes[robot_id]));
        ctx->ws.cached_speed[robot_id] = pet.numericalProperties[NumericalPropertyIndex::SPEED];
         
         
         
        ctx->sync_damage_resist_view(robot_id);
    }
}

 
 
 
 
 
bool place_switch(BattleContext* ctx, int robot_id, int target_slot) {
    if (!ctx || robot_id < 0 || robot_id > 1 || target_slot < 0 || target_slot >= 6) {
        return false;
    }
    if (ctx->on_stage[robot_id] == target_slot) {
        return false;   
    }
     
    ElfPet& old_pet = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]];
     
    ctx->invalidate_on_stage_effects(robot_id);
     
     
    for (auto* bucket : {&ctx->skills_effects, &ctx->soul_mark_effects,
                         &ctx->suit_effects, &ctx->passive_effects}) {
        bucket->cleanup(ctx->roundCount, ctx->round_effect_valid_id);
    }
     
     
     
     
    ctx->clear_hp_consume_marks(robot_id, ctx->on_stage[robot_id]);
    ctx->clear_hp_consume_marks_attached_by(robot_id, ctx->on_stage[robot_id]);
     
     
    if (!old_pet.soulMark.has_roster_nodes()) {
        old_pet.soulMark.deactivate_soul_mark(ctx, robot_id);
    }
     
    ctx->clear_on_stage_abnormal_statuses(robot_id);
     
     
     
     
    auto& incoming = ctx->seerRobot[robot_id].elfPets[target_slot];
    if (incoming.soulMark.id == 2209 && !ctx->is_boss_challenge) {
        std::array<int, 6> previous{};
        std::copy_n(ctx->ability_levels[robot_id], previous.size(), previous.begin());
        incoming.on_stage_storage[1770020] = previous;
    }
    ctx->clear_ability_levels(robot_id);
     
     
    old_pet.on_stage_storage.clear();
     
    ctx->prev_on_stage_slot[robot_id] = ctx->on_stage[robot_id];
    ctx->prev_on_stage_elem[robot_id] = {old_pet.elementalAttributes[0],
                                         old_pet.elementalAttributes[1]};
     
    ctx->on_stage[robot_id] = target_slot;
     
    ctx->sync_on_stage_trait(robot_id);
     
     
    ctx->pet_death_notified[robot_id][target_slot] = false;
    return true;
}

void enter_switch(BattleContext* ctx, int robot_id, SwitchCause cause) {
     
    ctx->passive_effects.execute_at(State::OPERATION_ENTER_EXIT_STAGE, robot_id, ctx);
    const int target_slot = ctx->on_stage[robot_id];
     
    {
        ElfPet& new_pet = ctx->getPet(robot_id);
        new_pet.soulMark.activate_soul_mark(ctx, robot_id,  true, target_slot,
                                             true);
        new_pet.soulMark.register_updater(ctx, robot_id);
    }
     
    sync_workspace_from_on_stage(ctx);
     
     
     
     
     
     
     
    {
        BattleEvent enter_stage{EventType::EVENT_ENTER_STAGE, robot_id, 1 - robot_id, 0};
        enter_stage.switch_cause = static_cast<int>(cause);
        ctx->event_center_.emit(enter_stage);
    }

     
     
     
     
     
}

void perform_switch(BattleContext* ctx, int robot_id, int target_slot,
                    SwitchCause cause = SwitchCause::ACTIVE) {
    if (place_switch(ctx, robot_id, target_slot)) enter_switch(ctx, robot_id, cause);
}

 
inline SwitchCause switch_cause_for_op(const BattleContext* ctx, int side) {
    return ctx->roundChoice[side][0] == static_cast<int>(BattleFsm::ActionType::EXPEL)
               ? SwitchCause::EXPELLED
               : SwitchCause::ACTIVE;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
void apply_forced_expels(BattleContext* ctx) {
    if (!ctx) {
        return;
    }
    const int order[2] = {ctx->host_side, ctx->challenger_side()};
    for (int side : order) {
        if (ctx->forced_expel_pending[side] == 0) {
            continue;
        }
        ctx->forced_expel_pending[side] = 0;    
        const int victim_slot = ctx->on_stage[side];
        if (victim_slot < 0 || victim_slot >= 6) {
            continue;
        }
        if (ctx->seerRobot[side].elfPets[victim_slot].hp <= 0) {
            continue;    
        }
         
        ChanceOption candidates[6];
        int candidate_count = 0;
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& p = ctx->seerRobot[side].elfPets[slot];
            if (slot != victim_slot && p.hp > 0 && !p.is_locked) {
                candidates[candidate_count++] = {slot, 1};
            }
        }
        if (candidate_count == 0) {
            continue;    
        }
        const int pick = ctx->choose_legacy_slot({candidates, static_cast<std::size_t>(candidate_count)},
            chance_site(ChanceSiteKind::ForcedExpel, 0, 0, side, victim_slot), ChanceSingleton::ConsumeDraw);
        ctx->rewrite_round_choice(side, static_cast<int>(BattleFsm::ActionType::EXPEL), pick);
        if (BattleFsm::routine_logging_enabled(*ctx)) {
            log_battle_line("INFO", "forced expel: side=" + std::to_string(side)
                                        + " victim_slot=" + std::to_string(victim_slot)
                                        + " -> slot=" + std::to_string(pick));
        }
    }
     
     
    for (int side = 0; side < 2; ++side) {
        if (ctx->roundChoice[side][0] == static_cast<int>(BattleFsm::ActionType::EXPEL)
            && ctx->on_stage[side] != ctx->roundChoice[side][1]) {
            perform_switch(ctx, side, ctx->roundChoice[side][1], SwitchCause::EXPELLED);
        }
    }
}

void clear_red_damage_roll(BattleWorkspace& ws, int attacker_id) {
    ws.red_damage_roll_min[attacker_id] = ws.red_damage_roll_max[attacker_id] = -1;
}

void scale_red_damage(Calculation::DamageRolls& rolls, int64_t factor, int divisor,
                      int checked_boost_pct = 0) {
    const auto scale = [=](int value, bool endpoint) {
        const int64_t product = static_cast<int64_t>(value) * factor;
        if (product >= std::numeric_limits<int>::min() && product <= std::numeric_limits<int>::max()) {
            return static_cast<int>(product) / divisor;
        }
        if (endpoint) {
            return -1;  
        }
        if (checked_boost_pct > 0) {
            return checked_pct_mul(value, checked_boost_pct, "battleFsm 增益重算");
        }
         
        return value * static_cast<int>(factor) / divisor;
    };
    rolls.sampled = scale(rolls.sampled, false);
    if (rolls.low >= 0 && rolls.high >= 0) {
        rolls.low = scale(rolls.low, true);
        rolls.high = scale(rolls.high, true);
    }
}

void stage_simple_attack_damage(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return;
    }

    clear_red_damage_roll(ctx->ws, attacker_id);
    clear_damage_snapshot(ctx->pendingDamage);
    clear_damage_snapshot(ctx->resolvedDamage);

    const int defender_id = 1 - attacker_id;
    const int skill_index = resolve_selected_skill_index(ctx, attacker_id);
    if (skill_index < 0) {
        return;
    }

     
     
    const Skills* executing = resolve_executing_skill(ctx, attacker_id);
    if (!executing) {
        return;
    }
    const Skills& skill = *executing;
    DamageSnapshot snapshot;
    snapshot.attackerId = attacker_id;
    snapshot.defenderId = defender_id;
     
     
     
     
     
    const double saved_restraint_view = ctx->ws.restraint_view[attacker_id];
    const bool attack_optimal = ctx->ws.optimal_elem_rounds[attacker_id] > 0;
    const bool defend_optimal = ctx->ws.optimal_elem_rounds[defender_id] > 1;
    const bool optimal_armed = saved_restraint_view < 0.0 && attack_optimal != defend_optimal;
    if (optimal_armed) {
        const auto& elem_view = ctx->ws.skill_element_view[attacker_id];
        double best = Calculation::calculateRestraintMultiples(
            elem_view, ctx->ws.view_elementalAttributes[defender_id]);
        const auto consider = [&](int first, int second) {
            const int pair[2] = {first, second};
            if (first == 0 && second == 0) return;
            const double x = Calculation::calculateRestraintMultiples(elem_view, pair);
            best = attack_optimal ? std::max(best, x) : std::min(best, x);
        };
        const auto consider_split = [&](int first, int second) {
            consider(first, second);
            for (int id : {first, second}) {
                consider(id, 0);
                const auto parts = ElementalAttributes::componentsOf(id);
                consider(parts.first, 0);
                consider(parts.second, 0);
            }
        };
        const auto& now = ctx->ws.view_elementalAttributes[defender_id];
        consider_split(now[0], now[1]);
        if (attack_optimal && ctx->prev_on_stage_slot[defender_id] >= 0) {
            consider_split(ctx->prev_on_stage_elem[defender_id][0], ctx->prev_on_stage_elem[defender_id][1]);
        }
        ctx->ws.restraint_view[attacker_id] = best;
    }
     
    int levels_now[2][6];
    std::copy_n(&ctx->ws.view_levels[0][0], 12, &levels_now[0][0]);
    if (std::exchange(ctx->ws.hit_levels_set, false)) {
        for (int side = 0; side < 2; ++side) {
            for (int i = 0; i < 6; ++i) {
                int& level = ctx->ws.view_levels[side][i];
                if (level == ctx->ws.hit_levels_after[side][i]) level = ctx->ws.hit_levels[side][i];
            }
        }
    } else if (ctx->ws.hit_purge.targeted[attacker_id] && ctx->ws.hit_purge.targeted[defender_id]) {
         
         
        auto use_initial = [&](int side, NumericalPropertyIndex property) {
            const int stat = static_cast<int>(property);
            auto& w = ctx->ws;
            int& level = w.view_levels[side][stat];
            if (w.hit_purge.removed[side][stat] && w.hit_levels[side][stat] > 0 &&
                level == 0 && w.hit_levels_after[side][stat] == level)
                level = w.hit_levels[side][stat];
        };
        use_initial(attacker_id, NumericalPropertyIndex::PHYSICAL_ATTACK);
        use_initial(attacker_id, NumericalPropertyIndex::SPECIAL_ATTACK);
        use_initial(defender_id, NumericalPropertyIndex::DEFENSE);
        use_initial(defender_id, NumericalPropertyIndex::SPECIAL_DEFENSE);
    }
    auto rolls = Calculation::calculateDamage(attacker_id, ctx->ws, skill, [ctx] {
        return ctx->sample_red_damage_variance();
    });
    std::copy_n(&levels_now[0][0], 12, &ctx->ws.view_levels[0][0]);
    if (optimal_armed) {
        ctx->ws.restraint_view[attacker_id] = saved_restraint_view;
    }
     
     
    {
        int boost_sum = 0;
        ab_audit(ctx, 2, attacker_id, ctx->attack_boost_grants[attacker_id].size(),
                 ctx->attack_boost_grants[attacker_id].data());
        for (const auto& g : ctx->attack_boost_grants[attacker_id]) {
            if (g.stage == BattleContext::BoostStage::Formula) boost_sum += g.pct;
        }
        if (boost_sum > 0) {
            scale_red_damage(rolls, 100LL + boost_sum, 100, boost_sum);
        }
    }
     
     
     
     
     
     
     
     
     
     
     
     
    if (ctx->crit_happened[attacker_id]) {
        const int crit_mult = ctx->ws.cached_crit_damage[attacker_id];   
        scale_red_damage(rolls, crit_mult, 100);                        
         
         
        const bool crit_resist_pierced =
            ctx->rule_center_.has_attach_pierce(ctx, attacker_id, kPierceResistBoost,
                                                ctx->roundCount);
        const int crit_resist = crit_resist_pierced
            ? ctx->ws.base_resist_pct[defender_id][0]
            : ctx->ws.eff_crit_resist_pct[defender_id];
        if (crit_resist > 0 && ctx->event_center_.has_watchers(EventType::EVENT_RESISTANCE_TRIGGERED))
            ctx->event_center_.emit({EventType::EVENT_RESISTANCE_TRIGGERED,attacker_id,defender_id,crit_resist});
        scale_red_damage(rolls, 100 - crit_resist, 100);               
        snapshot.isCrit = true;
    }
     
     
     
     
     
     
     
     
     
     
     
     
     
    if (ctx->ws.combo_count_resolver[attacker_id]) {
        const int resolved = std::max(1, ctx->ws.combo_count_resolver[attacker_id](ctx));
        ctx->ws.combo_view[attacker_id].materialize(resolved);
        ctx->ws.combo_count_resolver[attacker_id] = nullptr;
    }
    const int combo_count = std::max(1, static_cast<int>(ctx->ws.combo_view[attacker_id]));
    if (combo_count > 1) {
        scale_red_damage(rolls, combo_count, 1);
    }
    if (rolls.low >= 0 && rolls.high >= 0) {
        ctx->ws.red_damage_roll_min[attacker_id] = std::min(rolls.low, rolls.high);
        ctx->ws.red_damage_roll_max[attacker_id] = std::max(rolls.low, rolls.high);
    }
    snapshot.base = rolls.sampled;
    snapshot.hitCount = combo_count;
    snapshot.afterAdd = snapshot.base;
    snapshot.afterMul = snapshot.base;
    snapshot.final = snapshot.base;
    snapshot.addPct = 0;
    snapshot.mulCoef = 1.0;
    snapshot.isRed = true;
    snapshot.isDirect = false;
    snapshot.isFixed = false;
    snapshot.isTrueDamage = false;
    snapshot.isWhiteNumber = false;
     
     
     
    snapshot.isCrit = ctx->crit_happened[attacker_id];

    ctx->pendingDamage = snapshot;
    ctx->resolvedDamage = snapshot;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
void apply_crit_defense_break(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1 || !ctx->crit_happened[attacker_id]) {
        return;
    }
    const Skills* executing = resolve_executing_skill(ctx, attacker_id);
    if (!executing) {
        return;
    }
    crit_defense_break(ctx, 1 - attacker_id, static_cast<int>(executing->type));
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
bool variable_power_requested(const BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return false;
    }
    return ctx->ws.skill_power_view[attacker_id].rewritten
        || ctx->ws.combo_view[attacker_id].rewritten
        || static_cast<int>(ctx->ws.combo_view[attacker_id]) > 1;
}

 
 
 
 
 
bool variable_power_rewritten_by_effect(const BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return false;
    }
    return ctx->ws.skill_power_view[attacker_id].rewritten
        || ctx->ws.combo_view[attacker_id].rewritten;
}

 
 
bool restore_panel_power(BattleContext* ctx, int actor) {
    auto& power = ctx->ws.skill_power_view[actor];
    if (power.rewritten || power.value < 0) return false;
    const Skills* skill = resolve_executing_skill(ctx, actor);
    if (!skill || skill->power <= 0 || (power.value + power.fraction) * 2 != skill->power)
        return false;
    power.materialize(skill->power);
    return true;
}

 
void run_power_effects(BattleContext* ctx, int actor, State state) {
    auto& power = ctx->ws.skill_power_view[actor];
    const auto initial = power;
    const bool restored = restore_panel_power(ctx, actor);
    ctx->execute_registered_actions(actor, state);
    if (restored && !power.rewritten) power = initial;
}

void apply_variable_power_recalc(BattleContext* ctx, int attacker_id) {
    if (!variable_power_requested(ctx, attacker_id)) {
        return;
    }
     
    if (!ctx->ws.skill_power_view[attacker_id].rewritten) {
        const Skills* skill = resolve_executing_skill(ctx, attacker_id);
        if (skill && std::none_of(skill->rawEffectRecords.begin(), skill->rawEffectRecords.end(),
            [](const auto& r) { return r.effect_id == 31 || r.effect_id == 612; }))
            restore_panel_power(ctx, attacker_id);
    }
    stage_simple_attack_damage(ctx, attacker_id);    
}

void apply_resolved_damage(BattleContext* ctx) {
    if (!ctx) {
        return;
    }

    const DamageSnapshot& damage = ctx->resolvedDamage;
    if (damage.defenderId < 0 || damage.defenderId > 1 || damage.final <= 0) {
         
        if (damage.attackerId >= 0 && damage.attackerId <= 1 && damage.defenderId >= 0 && damage.defenderId <= 1) {
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_ATTACK_BLOCKED,
                                                 damage.attackerId, damage.defenderId, 0});
        }
        return;
    }

    ElfPet& defender = ctx->seerRobot[damage.defenderId].elfPets[ctx->on_stage[damage.defenderId]];
    const int hp_before = defender.hp;
    if (hp_before <= 0) {
         
         
         
        return;
    }
     
    const DamageKind kind = damage.isTrueDamage ? DamageKind::TRUE_DMG
                         : (damage.isFixed ? DamageKind::FIXED : DamageKind::NORMAL);
    const int target = damage.defenderId;
    const int taken = land_resolved_attack(ctx, target, damage.final, kind, damage.attackerId);

     
     
    if (taken > 0) {
        ctx->ws.round_taken_attack_damage[target] += taken;
    }

    if (!BattleFsm::routine_logging_enabled(*ctx)) {
        return;
    }
    const int attacker_id = damage.attackerId;
    const int defender_id = damage.defenderId;
    const int skill_index = resolve_selected_skill_index(ctx, attacker_id);
    std::string skill_name = "unknown";
    if (skill_index >= 0 && skill_index < 5) {
        skill_name = ctx->seerRobot[attacker_id].elfPets[ctx->on_stage[attacker_id]].skills[skill_index].name;
    }

    const int red_damage = damage.isRed ? damage.final : 0;
    const int fixed_damage = damage.isFixed ? damage.final : 0;
    const int percent_damage = 0;

    std::ostringstream oss;
    oss << attacker_id << "号机器人"
        << ctx->seerRobot[attacker_id].elfPets[ctx->on_stage[attacker_id]].name
        << " 使用" << skill_name
        << " 对 " << defender_id << "号机器人"
        << defender.name
        << " 造成红伤=" << red_damage
        << (damage.hitCount > 1 ? ("（" + std::to_string(damage.hitCount) + "连击）") : "")
        << " 固定伤害=" << fixed_damage
        << " 百分比伤害=" << percent_damage
        << " hp:" << hp_before << "->" << defender.hp;
    log_battle_line("INFO", oss.str());
}

 
 
void finish_attack_damage(BattleContext* ctx, int attacker_id) {
    apply_variable_power_recalc(ctx, attacker_id);
     
     
     
     
     
    ctx->ws.raw_attack_damage[attacker_id] = ctx->resolvedDamage.final;
     
     
    const bool attribute_skill =
        ctx->ws.skill_type_view[attacker_id] == static_cast<int>(SkillType::Attribute);
    ctx->damage_pipeline_.run(ctx, attacker_id, 1 - attacker_id,
                              attribute_skill ? ~DamagePipeline::phase_bit(DamagePhase::FLOOR)
                                              : DamagePipeline::kAllPhases);
     
    ctx->ws.skill_power_view[attacker_id].consume();
    ctx->ws.combo_view[attacker_id].consume();
     
    if (ctx->ws.hit_invalid_zero_damage[attacker_id]) {
        ctx->resolvedDamage.final = 0;
    }
    apply_resolved_damage(ctx);
     
     
     
    if (ctx->ws.combo_hit_hook[attacker_id]) {
        const int hits = std::max(1, ctx->resolvedDamage.hitCount);
        if (ctx->resolvedDamage.final > 0 && ctx->resolvedDamage.defenderId >= 0
            && ctx->resolvedDamage.defenderId <= 1) {
            for (int hit_index = 1; hit_index <= hits; ++hit_index) {
                ctx->ws.combo_hit_hook[attacker_id](ctx, hit_index);
            }
        }
        ctx->ws.combo_hit_hook[attacker_id] = nullptr;
    }
     
     
     
     
     
     
     
     
    if (ade_c1f66584::anomaly_effect(ctx,
            attacker_id, static_cast<int>(AbnormalStatusId::ThunderRelease))) {
        const int dealt = ctx->ws.raw_attack_damage[attacker_id];
        const int victim = 1 - attacker_id;
        if (dealt > 0 && ctx->getPet(victim).hp > 0) {
            const int extra = dealt * 60 / 100;
            if (extra > 0) {
                deal_damage(ctx, victim, extra, DamageKind::TRUE_DMG, attacker_id);
            }
        }
    }
     
     
     
    trait_instant_kill_zero_hook(ctx, attacker_id);
     
     
    trait_survive_lethal_hook(ctx, 1 - attacker_id);
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void run_attack_damage_from_invalid_skill(BattleContext* ctx, int attacker_id) {
    if (!variable_power_rewritten_by_effect(ctx, attacker_id)) {
        return;    
                   
    }
    stage_simple_attack_damage(ctx, attacker_id);    
    finish_attack_damage(ctx, attacker_id);          
}

 
 
 
 
void run_invalid_skill_damage_hooks(BattleContext* ctx, int attacker_id) {
    if (!ctx || ctx->invalid_skill_damage_hooks.empty()) {
        return;
    }
    if (ctx->ws.skill_type_view[attacker_id] == static_cast<int>(SkillType::Attribute)) {
        return;    
    }
    if (variable_power_rewritten_by_effect(ctx, attacker_id)) {
        return;    
                   
    }
    for (auto& hook : ctx->invalid_skill_damage_hooks) {
        if (hook && hook(ctx, attacker_id)) {
            stage_simple_attack_damage(ctx, attacker_id);
            finish_attack_damage(ctx, attacker_id);
            return;
        }
    }
}

int resolve_pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
 
 
 
 
 
 
 
 
 
 
 
void stage_action_start_abnormal_damage(BattleContext* ctx, int robot_id) {
    if (robot_id < 0 || robot_id > 1) {
        return;
    }

    ctx->ws.action_start_abnormal_damage_pending[robot_id] = false;
    ctx->ws.action_start_abnormal_damage_count[robot_id] = 0;

    ElfPet& pet = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]];
    if (pet.hp <= 0) {
        return;
    }

    const int max_hp = resolve_pet_max_hp(pet);
    if (max_hp <= 0) {
        return;
    }

    int count = 0;
    for (int status_id = 0; status_id <= kOfficialAbnormalStatusMaxId; ++status_id) {
         
        const bool flower = status_id == int(AbnormalStatusId::Poison) && flower180::active(ctx, robot_id);
        if (!flower && !ade_c1f66584::anomaly_effect(ctx, robot_id, status_id)) {
            continue;
        }
        const auto status = static_cast<AbnormalStatusId>(status_id);
        const AbnormalDamageProfile profile = abnormal_damage_profile(status);
        if (profile.timing != AbnormalDamageTiming::ActionStart) {
            continue;
        }
         
        if (profile.chance_pct < 100 && !ctx->roll_legacy_gate(profile.chance_pct, 100,
                engine_chance(EngineChanceRule::PeriodicAnomaly, status_id, robot_id, robot_id),
                ChanceSingleton::ConsumeDraw)) {
            continue;
        }
        int amount = profile.numerator;
        if (profile.denominator > 0) {
            amount = std::max(1, max_hp * profile.numerator / profile.denominator);
        }
        if (flower) amount = std::max(1, max_hp / 6);
        if (amount <= 0 || count >= 8) {
            continue;
        }
        ctx->ws.action_start_abnormal_damage_ids[robot_id][count] = status_id;
        ctx->ws.action_start_abnormal_damage_amounts[robot_id][count] = amount;
        ++count;
    }

     
     
     
     
    if (count < 8 && !ade_c1f66584::anomaly_effect(ctx, robot_id, static_cast<int>(AbnormalStatusId::Burn))
        && has_virtual_burn(ctx, robot_id)) {
        ctx->ws.action_start_abnormal_damage_ids[robot_id][count] =
            static_cast<int>(AbnormalStatusId::Burn);
        ctx->ws.action_start_abnormal_damage_amounts[robot_id][count] =
            std::max(1, max_hp / 8);
        ++count;
    }

    if (count <= 0) {
        return;
    }

    ctx->ws.action_start_abnormal_damage_count[robot_id] = count;
    ctx->ws.action_start_abnormal_damage_pending[robot_id] = true;
}

void settle_staged_action_start_abnormal_damage(BattleContext* ctx, int robot_id) {
    if (robot_id < 0 || robot_id > 1) {
        return;
    }

    if (!ctx->ws.action_start_abnormal_damage_pending[robot_id]) {
        return;
    }

    const int count = ctx->ws.action_start_abnormal_damage_count[robot_id];
    for (int i = 0; i < count; ++i) {
        ElfPet& pet = ctx->seerRobot[robot_id].elfPets[ctx->on_stage[robot_id]];
        if (pet.hp <= 0) {
            break;    
        }
        const int status_id = ctx->ws.action_start_abnormal_damage_ids[robot_id][i];
        const int amount = ctx->ws.action_start_abnormal_damage_amounts[robot_id][i];
        const AbnormalDamageProfile profile =
            abnormal_damage_profile(static_cast<AbnormalStatusId>(status_id));
        DamageKind kind = DamageKind::FIXED;
        switch (profile.tier) {
            case AbnormalDamageTier::TruePercent: kind = DamageKind::TRUE_DMG; break;
            case AbnormalDamageTier::Percent:     kind = DamageKind::PERCENT_VALUE; break;
            case AbnormalDamageTier::Fixed:       kind = DamageKind::FIXED; break;
            case AbnormalDamageTier::None:        continue;
        }
        const int hp_before = pet.hp;
         
        deal_damage(ctx, robot_id, amount, kind,  robot_id);
         
        if (profile.heal_opponent_equal) {
            const int actual = hp_before - ctx->getPet(robot_id).hp;
            if (actual > 0) {
                heal_amount(ctx, 1 - robot_id, actual);
            }
        }
    }

    ctx->ws.action_start_abnormal_damage_pending[robot_id] = false;
    ctx->ws.action_start_abnormal_damage_count[robot_id] = 0;
}

}  

BattleFsm::BattleFsm(bool enable_debug)
    : BattleFsm(enable_debug, LogMode::Normal) {}

BattleFsm::BattleFsm(bool enable_debug, LogMode log_mode)
    : id_debug(enable_debug), log_mode_(log_mode) {
    bool enable_verbose_trace = false;
#ifdef BATTLE_FSM_VERBOSE_DEFAULT
    enable_verbose_trace = true;
#endif

    if (const char* env = std::getenv("BATTLE_FSM_VERBOSE")) {
        enable_verbose_trace = std::string_view(env) != "0";
    }
    verbose_trace_ = enable_verbose_trace;

    initHandler();
}

BattleFsm::~BattleFsm() {
}

void BattleFsm::initHandler() {
    stateHandlerMap[State::GAME_START] = &BattleFsm::handle_GameStart;
    stateHandlerMap[State::OPERATION_ENTER_EXIT_STAGE] = &BattleFsm::handle_OperationEnterExitStage;
    stateHandlerMap[State::OPERATION_CHOOSE_SKILL_MEDICAMENT] = &BattleFsm::handle_OperationChooseSkillMedicament;
    stateHandlerMap[State::OPERATION_PROTECTION_MECHANISM_1] = &BattleFsm::handle_OperationProtectionMechanism1;
    stateHandlerMap[State::OPERATION_ENTER_STAGE] = &BattleFsm::handle_OperationEnterStage;
    stateHandlerMap[State::BATTLE_ROUND_START] = &BattleFsm::handle_BattleRoundStart;
    stateHandlerMap[State::BATTLE_FIRST_MOVE_RIGHT] = &BattleFsm::handle_BattleFirstMoveRight;
    stateHandlerMap[State::BATTLE_FIRST_ACTION_START] = &BattleFsm::handle_BattleFirstActionStart;
    stateHandlerMap[State::BATTLE_FIRST_BEFORE_SKILL_HIT] = &BattleFsm::handle_BattleFirstBeforeSkillHit;
    stateHandlerMap[State::BATTLE_FIRST_ON_SKILL_HIT] = &BattleFsm::handle_BattleFirstOnSkillHit;
    stateHandlerMap[State::BATTLE_FIRST_SKILL_EFFECT] = &BattleFsm::handle_BattleFirstSkillEffect;
    stateHandlerMap[State::BATTLE_FIRST_ATTACK_DAMAGE] = &BattleFsm::handle_BattleFirstAttackDamage;
    stateHandlerMap[State::BATTLE_FIRST_AFTER_ACTION] = &BattleFsm::handle_BattleFirstAfterAction;
    stateHandlerMap[State::BATTLE_FIRST_ACTION_END] = &BattleFsm::handle_BattleFirstActionEnd;
    stateHandlerMap[State::BATTLE_FIRST_AFTER_ACTION_END] = &BattleFsm::handle_BattleFirstAfterActionEnd;
    stateHandlerMap[State::BATTLE_FIRST_EXTRA_ACTION] = &BattleFsm::handle_BattleFirstExtraAction;
    stateHandlerMap[State::BATTLE_FIRST_MOVER_DEATH] = &BattleFsm::handle_BattleFirstMoverDeath;
    stateHandlerMap[State::BATTLE_SECOND_ACTION_START] = &BattleFsm::handle_BattleSecondActionStart;
    stateHandlerMap[State::BATTLE_SECOND_BEFORE_SKILL_HIT] = &BattleFsm::handle_BattleSecondBeforeSkillHit;
    stateHandlerMap[State::BATTLE_SECOND_ON_SKILL_HIT] = &BattleFsm::handle_BattleSecondOnSkillHit;
    stateHandlerMap[State::BATTLE_SECOND_SKILL_EFFECT] = &BattleFsm::handle_BattleSecondSkillEffect;
    stateHandlerMap[State::BATTLE_SECOND_ATTACK_DAMAGE] = &BattleFsm::handle_BattleSecondAttackDamage;
    stateHandlerMap[State::BATTLE_SECOND_AFTER_ACTION] = &BattleFsm::handle_BattleSecondAfterAction;
    stateHandlerMap[State::BATTLE_SECOND_ACTION_END] = &BattleFsm::handle_BattleSecondActionEnd;
    stateHandlerMap[State::BATTLE_SECOND_AFTER_ACTION_END] = &BattleFsm::handle_BattleSecondAfterActionEnd;
    stateHandlerMap[State::BATTLE_SECOND_EXTRA_ACTION] = &BattleFsm::handle_BattleSecondExtraAction;
    stateHandlerMap[State::BATTLE_ROUND_END] = &BattleFsm::handle_BattleRoundEnd;
    stateHandlerMap[State::BATTLE_SECOND_MOVER_DEATH] = &BattleFsm::handle_BattleSecondMoverDeath;
    stateHandlerMap[State::BATTLE_OLD_ROUND_END_1] = &BattleFsm::handle_BattleOldRoundEnd1;
    stateHandlerMap[State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS] = &BattleFsm::handle_BattleRoundReductionAllRoundMinus;
    stateHandlerMap[State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END] = &BattleFsm::handle_BattleRoundReductionNewRoundEnd;
    stateHandlerMap[State::BATTLE_OLD_ROUND_END_2] = &BattleFsm::handle_BattleOldRoundEnd2;
    stateHandlerMap[State::BATTLE_DEATH_TIMING] = &BattleFsm::handle_BattleDeathTiming;
    stateHandlerMap[State::BATTLE_DEFEAT_STATUS] = &BattleFsm::handle_BattleDefeatStatus;
    stateHandlerMap[State::BATTLE_OPPONENT_DEFEAT_STATUS] = &BattleFsm::handle_BattleOpponentDefeatStatus;
    stateHandlerMap[State::BATTLE_NEW_DEFEAT_MECHANISM] = &BattleFsm::handle_BattleNewDefeatMechanism;
    stateHandlerMap[State::OPERATION_PROTECTION_MECHANISM_2] = &BattleFsm::handle_OperationProtectionMechanism2;
    stateHandlerMap[State::BATTLE_AFTER_DEFEATED] = &BattleFsm::handle_BattleAfterDefeated;
    stateHandlerMap[State::CHOOSE_AFTER_DEATH] = &BattleFsm::handle_ChooseAfterDeath;
    stateHandlerMap[State::BATTLE_AFTER_DEFEATING_OPPONENT] = &BattleFsm::handle_BattleAfterDefeatingOpponent;
    stateHandlerMap[State::BATTLE_ROUND_COMPLETION] = &BattleFsm::handle_BattleRoundCompletion;
    stateHandlerMap[State::FINISHED] = &BattleFsm::handle_Finished;
}

void BattleFsm::addStateAction(State state, HandlerType action) {
    stateHandlerMap[state] = action;
}

bool BattleFsm::routine_logging_enabled(const BattleContext& context) noexcept {
    return !context.m_fsm || context.m_fsm->log_mode_ == LogMode::Normal;
}

void BattleFsm::bind_context_locked(BattleContext& context) {
    if (context.m_fsm && context.m_fsm != this) {
        throw std::logic_error("BattleContext is bound to a different BattleFsm");
    }
    context.m_fsm = this;
}

void BattleFsm::run(BattleContext* battleContext) {
    (void)run_loop(battleContext, false);
}

bool BattleFsm::run_loop(BattleContext* battleContext, bool one_state) try {
    if (!battleContext) throw std::invalid_argument("null BattleContext");
    SnapshotScope snapshot_scope(battleContext);
    bool dispatched = false;
    {
        std::lock_guard<std::mutex> guard(battleContext->run_mutex);
        bind_context_locked(*battleContext);
         
         
        constexpr unsigned observed_peak = 62;
        battleContext->event_center_.begin_action(observed_peak * 16);

         
        const bool single_shot = one_state || battleContext->debug_step_mode ||
            battleContext->breakpoints.count(static_cast<int>(battleContext->currentState)) > 0;

         
         
         
        while (true) {
            if (runInternal(battleContext)) {
                 
                break;
            }
            dispatched = true;
            if (battleContext->currentState == State::FINISHED) {
                break;
            }
            if (single_shot) {
                 
                 
                break;
            }
        }
    }   

     
     
     
    if (battleContext->control_block_ != nullptr) {
        battleContext->control_block_->on_fsm_paused(battleContext);
    }
    return dispatched;
} catch (const EventCenter::Limit& e) {
    const auto& c = *battleContext;
    std::ostringstream detail;
    detail << e.what() << " round=" << c.roundCount;
    for (int side : {0, 1}) {
        const auto& pet = c.seerRobot[side].elfPets[c.on_stage[side]];
        detail << " pet=" << pet.id << " soul=" << pet.soulMark.id;
        const int slot = c.executing_skill_slot(side);
        if (c.roundChoice[side][0] != 1 || slot < 0) continue;
        const auto& skill = pet.skills[slot];
        detail << " move=" << skill.id << " effects=";
        for (const auto& fx : skill.rawEffectRecords) detail << fx.effect_id << ',';
    }
    throw EventCenter::Limit(detail.str());
}

bool BattleFsm::runInternal(BattleContext* battleContext) {
     
     
     
    if (battleContext->finish_flag
        && battleContext->currentState != State::FINISHED) {
        battleContext->finish_battle();    
    }
    if (battleContext->need_input()) {
         
         
        battleContext->control_block_->wait_for_input(battleContext);
        return true;
    }

    auto it = stateHandlerMap.find(battleContext->currentState);
    if (it != stateHandlerMap.end()) {
        const State before_state = battleContext->currentState;
        const int previous[2] = {battleContext->on_stage[0], battleContext->on_stage[1]};
        trace_fsm(battleContext, "before");
        HandlerType handler = it->second;
        (this->*handler)(battleContext);
        if (before_state != battleContext->currentState) {
            trace_fsm(battleContext, "after-transition");
        } else {
            trace_fsm(battleContext, "after");
        }
         
         
        battleContext->event_center_.drain(battleContext, battleContext->roundCount);
         
         
        for (int s : {0, 1}) {
            if (previous[s] < 0 || previous[s] >= 6 || previous[s] == battleContext->on_stage[s]) continue;
            auto& old = battleContext->seerRobot[s].elfPets[previous[s]];
            old.shield_bank_.clear();
            old.hood_bank_.clear();
        }
         
         
        if ((before_state == State::BATTLE_AFTER_DEFEATED || before_state == State::CHOOSE_AFTER_DEATH)
            && battleContext->is_empty && !battleContext->finish_flag) {
            for (int pass = 0; pass < 8 && field_has_on_stage_death(battleContext); ++pass) {
                funnel_on_stage_deaths(battleContext, DefeatCause::EFFECT);
                if (battleContext->event_center_.quiescent()) break;
                battleContext->event_center_.drain(battleContext, battleContext->roundCount);
                if (battleContext->finish_flag) break;
            }
            if (!battleContext->finish_flag && field_has_on_stage_death(battleContext)) {
                battleContext->currentState = State::CHOOSE_AFTER_DEATH;
                const bool dead0 = battleContext->getPet(0).hp <= 0;
                const bool dead1 = battleContext->getPet(1).hp <= 0;
                if (dead0 != dead1) battleContext->set_current_player(dead0 ? 0 : 1);
            }
        }
         
         
        if (battleContext->effect_arg_faulted) {
            battleContext->drain_effect_arg_faults();
        }
         
         
        record_tape_sample(battleContext, before_state);
        return false;
    } else {
        std::cerr << "No handler for state: " << static_cast<int>(battleContext->currentState) << std::endl;
        return true;
    }
}

 
void BattleFsm::record_tape_sample(BattleContext* ctx, State state) {
    if (!ctx->tape_.enabled()) {
        return;
    }
    if (ctx->tape_.overflowed()) {
         
         
        return;
    }

     
    auto take = [ctx](int side, int& hp, int& max_hp, int& pet_id, std::string& pet_name,
                      int& pet_slot) {
        const int slot = ctx->on_stage[side];
        if (slot < 0 || slot >= 6) {
            hp = -1;
            max_hp = -1;
            pet_id = -1;
            pet_name.clear();
            pet_slot = -1;
            return;
        }
        const ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        hp = pet.hp;
        max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
        pet_id = pet.id;
        pet_name = pet.name;
        pet_slot = slot;
    };

    int hp[2] = {0, 0};
    int max_hp[2] = {0, 0};
    int pet_id[2] = {-1, -1};
    std::string pet_name[2];
    int pet_slot[2] = {-1, -1};
    take(0, hp[0], max_hp[0], pet_id[0], pet_name[0], pet_slot[0]);
    take(1, hp[1], max_hp[1], pet_id[1], pet_name[1], pet_slot[1]);

    int levels[2][kSampleLevelSlots] = {};
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < kSampleLevelSlots; ++slot) {
            levels[side][slot] = ctx->ability_levels[side][slot];
        }
    }

    ctx->tape_.record(static_cast<int>(state), ctx->roundCount, ctx->current_player_id_, hp, max_hp,
                      levels, ctx->ws.pendingDamage.final, ctx->ws.resolvedDamage.final,
                      pet_id, pet_name, pet_slot);
}

void BattleFsm::operation(BattleContext* battleContext, int robotId, ActionType actionType, int index,
                          bool is_forced) {
    if (!battleContext) throw std::invalid_argument("null BattleContext");
    if (robotId < 0 || robotId >= 2) throw std::out_of_range("invalid robot id");
     
    bind_context_locked(*battleContext);
    SnapshotScope snapshot_scope(battleContext);

    int &on_stage = battleContext->on_stage[robotId];
    if (on_stage < 0 || on_stage >= 6) {
        std::cerr << "Invalid on-stage pet index: " << on_stage << std::endl;
        return;
    }
    auto &robot = battleContext->seerRobot[robotId];
    auto &pet = robot.elfPets[on_stage];

    switch (actionType) {
        case ActionType::SELECT_SKILL:
            if (index < 0 || index >= 5) {
                std::cerr << "Invalid skill index: " << index << std::endl;
                return;
            }
            if (pet.skills[index].skill_usable(battleContext, robotId)) {
                battleContext->roundChoice[robotId][0] = static_cast<int>(ActionType::SELECT_SKILL);
                battleContext->roundChoice[robotId][1] = index;
            } else {
                std::cerr << "Skill not usable: " << pet.skills[index].name << std::endl;
            }
            break;
        case ActionType::USE_MEDICINE: {
             
             
             
             
            auto stock_it = robot.medicines.begin();
            if (index >= 0 && index < static_cast<int>(robot.medicines.size())) {
                std::advance(stock_it, index);
                robot.use_medicine(battleContext, robotId, stock_it->first);
            } else {
                std::cerr << "Invalid medicine index: " << index << std::endl;
            }
            battleContext->roundChoice[robotId][0] = static_cast<int>(ActionType::USE_MEDICINE);
            battleContext->roundChoice[robotId][1] = index;
            break;
        }
        case ActionType::NONE:
             
             
            battleContext->roundChoice[robotId][0] = static_cast<int>(ActionType::NONE);
            battleContext->roundChoice[robotId][1] = -1;
            break;
        case ActionType::CHOOSE_PET:
            if (index < 0 || index >= 6) {
                std::cerr << "Invalid pet index: " << index << std::endl;
                return;
            }
             
             
            if (!is_forced && is_active_switch_blocked(battleContext, robotId)) {
                std::cerr << "Cannot switch pet: restricted by abnormal status (stasis/crippled)"
                          << std::endl;
                return;
            }
             
             
            if (robot.elfPets[index].hp > 0
                && (is_forced || robot.elfPets[index].is_locked == false)) {
                battleContext->roundChoice[robotId][0] = static_cast<int>(ActionType::CHOOSE_PET);
                battleContext->roundChoice[robotId][1] = index;
            } else {
                std::cerr << "Cannot choose this pet: " << robot.elfPets[index].name << std::endl;
            }
            break;
        default:
             
             
             
            break;
    }

    if (verbose_trace_ && phase_logging_enabled()) {
        std::ostringstream oss;
        oss << "operation robot=" << robotId
            << " action=" << static_cast<int>(actionType)
            << " index=" << index
            << " roundChoice=[" << battleContext->roundChoice[robotId][0]
            << "," << battleContext->roundChoice[robotId][1] << "]";
        log(oss.str());
    }
}

bool BattleFsm::phase_logging_enabled() const noexcept {
    return debug_logging_enabled() || (g_snapshot_ctx && fsm::snapshot_enabled());
}

void BattleFsm::log(std::string_view message) {
    if (g_snapshot_ctx) {
        fsm::snapshot_record(*g_snapshot_ctx, message);
    }
    if (debug_logging_enabled()) {
        std::cout << "DEBUG: " << message << std::endl;
    }
}

void BattleFsm::trace_fsm(const BattleContext* battleContext, std::string_view phase) const {
    if (!verbose_trace_ || !debug_logging_enabled() || !battleContext) {
        return;
    }

    std::ostringstream oss;
    oss << "FSM_TRACE phase=" << phase
        << " state=" << state_name_cn(battleContext->currentState)
        << "(" << static_cast<int>(battleContext->currentState) << ")"
        << " round=" << battleContext->roundCount
        << " current_player=" << battleContext->current_player_id_
        << " waiting_empty=" << (battleContext->is_empty ? 1 : 0)
        << " pending_final=" << battleContext->pendingDamage.final
        << " resolved_final=" << battleContext->resolvedDamage.final;
    std::cout << oss.str() << std::endl;
}

void BattleFsm::General_Handler(BattleContext* battleContext, int robotId) {
    battleContext->execute_registered_actions(robotId, battleContext->currentState);
    battleContext->generateState();
}

void BattleFsm::handle_GameStart(BattleContext* battleContext) {
     
     
    if (battleContext->is_pvp_battle && battleContext->max_rounds == 50)
        battleContext->max_rounds = 49;
    log("Game Start.");
    battleContext->execute_registered_actions(-1, State::GAME_START);
    battleContext->generateState();
}

void BattleFsm::handle_OperationEnterExitStage(BattleContext* battleContext) {
    log("Operation: Enter/Exit Stage.");
     
     
     
     
     
     
     
     
     
    for (int i = 0; i < 2; ++i) {
         
         
        std::vector<int> activated_ids;
        auto activate_slot = [&](int slot, bool owner_on_stage) {
            if (slot < 0 || slot >= 6) {
                return;
            }
            ElfPet& pet = battleContext->seerRobot[i].elfPets[slot];
            if (pet.hp <= 0) {
                return;   
            }
            const int mark_id = pet.soulMark.id;
            if (mark_id > 0) {
                if (std::find(activated_ids.begin(), activated_ids.end(), mark_id)
                    != activated_ids.end()) {
                    return;   
                }
                activated_ids.push_back(mark_id);
            }
            pet.soulMark.activate_soul_mark(battleContext, i, owner_on_stage, slot);
            pet.soulMark.register_updater(battleContext, i);   
        };
        activate_slot(battleContext->on_stage[i],  true);
        for (int slot = 0; slot < 6; ++slot) {
            if (slot != battleContext->on_stage[i]) {
                activate_slot(slot,  false);
            }
        }
    }

     
     
     

     
     
     
    battleContext->execute_registered_actions(battleContext->host_side,
                                              State::OPERATION_ENTER_EXIT_STAGE);
    battleContext->execute_registered_actions(battleContext->challenger_side(),
                                              State::OPERATION_ENTER_EXIT_STAGE);
    battleContext->generateState();
}

void BattleFsm::handle_OperationChooseSkillMedicament(BattleContext* battleContext) {
    if (battleContext->m_buffer.size() < 4 * sizeof(int)) {
         
         
        battleContext->m_buffer.clear();
        battleContext->is_empty = true;
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: invalid input length\n",
            battleContext, this);
        return;
    }

    int buf[4] = {0};
    memcpy(buf, battleContext->m_buffer.data(), 4 * sizeof(int));
    battleContext->m_buffer.clear();
    battleContext->is_empty = true;

    if (buf[0] < 0 || buf[0] > 1) {
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: invalid player id\n",
            battleContext, this);
        return;
    }

    const int actor = buf[0];

     
     
     
     
    if (battleContext->forced_expel_pending[actor] != 0
        && static_cast<ActionType>(buf[1]) != ActionType::NONE) {
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: operation locked (forced expulsion), only skip allowed\n",
            battleContext, this);
        return;
    }

    const int old_type = battleContext->roundChoice[actor][0];
    const int old_index = battleContext->roundChoice[actor][1];
    battleContext->roundChoice[actor][0] = -1;
    battleContext->roundChoice[actor][1] = -1;
    operation(battleContext, buf[0], static_cast<ActionType>(buf[1]), buf[2]);

    const bool accepted =
        battleContext->roundChoice[actor][0] == buf[1] &&
        (static_cast<ActionType>(buf[1]) == ActionType::NONE ||
         battleContext->roundChoice[actor][1] == buf[2]);

    if (accepted) {
         
        if (static_cast<ActionType>(buf[1]) == ActionType::SELECT_SKILL) {
            ElfPet& pet = battleContext->seerRobot[actor].elfPets[battleContext->on_stage[actor]];
            Skills& clicked = pet.skills[buf[2]];
             
            const SkillSelectionResult sel = clicked.query_selectable(battleContext, actor);
            if (sel == SkillSelectionResult::SELECTABLE) {
                 
                 
                 
                 
                Skills* pending = resolve_replacement_skill(battleContext, actor);
                Skills& selection_target =
                    (battleContext->pending_skill_replacement[actor].active && pending)
                        ? *pending
                        : clicked;
                selection_target.on_selected(battleContext, actor);
            } else {
                 
                battleContext->roundChoice[actor][0] = old_type;
                battleContext->roundChoice[actor][1] = old_index;
                battleContext->control_block_->async_write(
                    battleContext->current_player_id_,
                    "Error: skill not selectable, please resubmit\n",
                    battleContext, this);
                return;
            }
        }
        battleContext->operation_collected[actor] = true;
         
         
         
         
         
         
         
         
         
        if (static_cast<ActionType>(buf[1]) == ActionType::CHOOSE_PET
            && battleContext->on_stage[actor] != buf[2]
            && battleContext->rule_center_.has_leave_cause_reclass(
                   battleContext, battleContext->roundCount,
                    [](BattleContext* c, int owner, int mark_id) {
                       return c->reclass_offfield_gate_pass(owner, mark_id);
                   })) {
            battleContext->rewrite_round_choice(
                actor, static_cast<int>(ActionType::EXPEL), buf[2]);
        }
         
         
         
         
        if (static_cast<ActionType>(buf[1]) == ActionType::CHOOSE_PET) {
             
             
            if (battleContext->on_stage[actor] != buf[2]) {
                const SwitchCause cause = switch_cause_for_op(battleContext, actor);
                 
                 
                 
                 
                const bool defer_for_host_first = battleContext->roundCount == 0
                    && actor == battleContext->challenger_side()
                    && !battleContext->operation_collected[battleContext->host_side];
                if (defer_for_host_first) {
                    battleContext->deferred_switch_slot[actor] = buf[2];
                } else {
                    perform_switch(battleContext, actor, buf[2], cause);
                     
                     
                     
                     
                     
                    if (cause == SwitchCause::ACTIVE) {
                        BattleEvent swap_ev{EventType::EVENT_SWAP, actor, 1 - actor, 0};
                        swap_ev.switch_cause = static_cast<int>(SwitchCause::ACTIVE);
                        battleContext->event_center_.emit(swap_ev);
                    }
                }
            }
        }
    } else {
        battleContext->roundChoice[actor][0] = old_type;
        battleContext->roundChoice[actor][1] = old_index;
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: action rejected, please resubmit\n",
            battleContext, this);
        return;
    }

    if (!battleContext->has_collected_both_operations()) {
        battleContext->set_current_player(battleContext->operation_collected[0] ? 1 : 0);
        return;
    }

     
     
     
    {
        const int chal = battleContext->challenger_side();
        const int slot = battleContext->deferred_switch_slot[chal];
        if (slot >= 0) {
            battleContext->deferred_switch_slot[chal] = -1;
            if (battleContext->on_stage[chal] != slot) {
                const SwitchCause cause = switch_cause_for_op(battleContext, chal);
                perform_switch(battleContext, chal, slot, cause);
                if (cause == SwitchCause::ACTIVE) {
                    BattleEvent swap_ev{EventType::EVENT_SWAP, chal, 1 - chal, 0};
                    swap_ev.switch_cause = static_cast<int>(SwitchCause::ACTIVE);
                    battleContext->event_center_.emit(swap_ev);
                }
            }
        }
    }

    if (routine_logging_enabled(*battleContext)) {
        std::ostringstream oss;
        oss << "round choices ready: p0=(" << battleContext->roundChoice[0][0] << "," << battleContext->roundChoice[0][1]
            << ") p1=(" << battleContext->roundChoice[1][0] << "," << battleContext->roundChoice[1][1] << ")";
        log_battle_line("INFO", oss.str());
    }

    battleContext->generateState();
}

void BattleFsm::handle_OperationProtectionMechanism1(BattleContext* battleContext) {
     
    battleContext->execute_registered_actions(battleContext->host_side,
                                              State::OPERATION_PROTECTION_MECHANISM_1);
    battleContext->execute_registered_actions(battleContext->challenger_side(),
                                              State::OPERATION_PROTECTION_MECHANISM_1);

    if (battleContext->seerRobot[0].elfPets[battleContext->on_stage[0]].hp <= 0)
        battleContext->seerRobot[0].elfPets[battleContext->on_stage[0]].hp = 1;
    if (battleContext->seerRobot[1].elfPets[battleContext->on_stage[1]].hp <= 0)
        battleContext->seerRobot[1].elfPets[battleContext->on_stage[1]].hp = 1;

    battleContext->generateState();
}

void BattleFsm::handle_OperationEnterStage(BattleContext* battleContext) {
    log("Operation: Enter Stage.");
    battleContext->execute_registered_actions(-1, State::OPERATION_ENTER_STAGE);
    battleContext->generateState();
}

void BattleFsm::handle_BattleRoundStart(BattleContext* battleContext) {
    log("Battle round start.");
    int preserved_round_choice[2][2];
    std::memcpy(preserved_round_choice, battleContext->roundChoice, sizeof(preserved_round_choice));
    battleContext->resetWorkspace();
     
     
    battleContext->ws.skill_use_seq_round_start[0] = battleContext->skill_use_seq[0];
    battleContext->ws.skill_use_seq_round_start[1] = battleContext->skill_use_seq[1];
    std::memcpy(battleContext->roundChoice, preserved_round_choice, sizeof(preserved_round_choice));
    for (int i = 0; i < 2; ++i) {
        if (!battleContext->operation_collected[i]) {
            battleContext->roundChoice[i][0] = -1;
            battleContext->roundChoice[i][1] = -1;
        }
    }
     
     
     
     
     
     
    apply_forced_expels(battleContext);
    sync_workspace_from_on_stage(battleContext);
     
     
     
     
     
     
     
     
     
     
    const int host = battleContext->host_side;
    const int other = battleContext->challenger_side();
    const int first = round_start_order::priority(*battleContext, other)
                    > round_start_order::priority(*battleContext, host) ? other : host;
    battleContext->execute_registered_actions(first, State::BATTLE_ROUND_START);
    battleContext->execute_registered_actions(1-first, State::BATTLE_ROUND_START);
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstMoveRight(BattleContext* battleContext) {
    log("Battle: Determine First Move Right.");
    auto &pr = battleContext->preemptive_right;
    pr = PreemptiveRight::NONE;
     
    memset(battleContext->ws.guaranteed_first, 0, sizeof(battleContext->ws.guaranteed_first));
    battleContext->execute_registered_actions(0, State::BATTLE_FIRST_MOVE_RIGHT);
    battleContext->execute_registered_actions(1, State::BATTLE_FIRST_MOVE_RIGHT);
     
     
     
     
     
     
     
     
     
     
     
     
    for (int side = 0; side < 2; ++side) {
        if (ade_c1f66584::anomaly_effect(battleContext,
                side, static_cast<int>(AbnormalStatusId::Bind))) {
            battleContext->ws.preemptive_level[side] = 0;
        }
         
         
        if (battleContext->ws.priority_nullified[side]) {
            battleContext->ws.preemptive_level[side] = 0;
        }
        if (ade_c1f66584::anomaly_effect(battleContext,
                side, static_cast<int>(AbnormalStatusId::Overclock))) {
            battleContext->ws.preemptive_level[side] += 1;
        }
    }
     
     
    const bool cast0 = is_skill_action(battleContext, 0);
    const bool cast1 = is_skill_action(battleContext, 1);
    if (!cast0 || !cast1) {
        const int first = cast0 ? 0 : cast1 ? 1 : battleContext->challenger_side();
        pr = first == 0 ? PreemptiveRight::SEER_ROBOT_1 : PreemptiveRight::SEER_ROBOT_2;
        battleContext->generateState();
        return;
    }
     
    if (pr != PreemptiveRight::NONE) {
        log("Preemptive right determined by effects.");
        battleContext->generateState();
        return;
    }
     
    const int kGf0 = battleContext->ws.guaranteed_first[0];
    const int kGf1 = battleContext->ws.guaranteed_first[1];
    if (kGf0 > 0 || kGf1 > 0) {
        if (kGf0 > kGf1) {
            pr = PreemptiveRight::SEER_ROBOT_1;
            log("Preemptive right determined by guaranteed-first tier: player0 wins.");
        } else if (kGf0 < kGf1) {
            pr = PreemptiveRight::SEER_ROBOT_2;
            log("Preemptive right determined by guaranteed-first tier: player1 wins.");
        } else {
            pr = battleContext->host_side == 0 ? PreemptiveRight::SEER_ROBOT_1
                                               : PreemptiveRight::SEER_ROBOT_2;
        }
    }
    if (pr == PreemptiveRight::NONE) {
     
     
    if (battleContext->ws.preemptive_level[0] > battleContext->ws.preemptive_level[1]) {
        pr = PreemptiveRight::SEER_ROBOT_1;
        log("Preemptive right determined by preemptive level: player0 wins.");
    } else if (battleContext->ws.preemptive_level[0] < battleContext->ws.preemptive_level[1]) {
        pr = PreemptiveRight::SEER_ROBOT_2;
        log("Preemptive right determined by preemptive level: player1 wins.");
    } else {
         
         
         
         
        const auto speed = [&](int side) {
            auto& ws = battleContext->ws;
            const int foe = 1 - side;
            const auto& skills = battleContext->getPet(foe).skills;
            const int slot = battleContext->roundChoice[foe][1];
            auto& level = ws.view_levels[side][static_cast<int>(NumericalPropertyIndex::SPEED)];
            const bool invert = level > 0 && slot >= 0 && slot < int(skills.size()) &&
                std::any_of(skills[slot].rawEffectRecords.begin(), skills[slot].rawEffectRecords.end(),
                            [](const auto& rec) { return rec.effect_id == 1767; });
             
             
            const int original=level;
            const bool pierce=level>0 && slot>=0 && slot<int(skills.size()) &&
                std::any_of(skills[slot].rawEffectRecords.begin(),skills[slot].rawEffectRecords.end(),
                            [](const auto& rec){return rec.effect_id==2327;});
            if (invert) level=-level;
            else if (pierce) level=0;
            const int value = ws.getTempAbilityValue(side, NumericalPropertyIndex::SPEED);
             
             
            if (observe_speed) observe_speed(side,ws,value-ws.speed_ignore_points[side]);
            level=original;
            return value - ws.speed_ignore_points[side];
        };
        const int spd0 = speed(0);
        const int spd1 = speed(1);
        if (spd0 > spd1) {
            pr = PreemptiveRight::SEER_ROBOT_1;
            log("Preemptive right determined by speed: player0 wins.");
        } else if (spd0 < spd1) {
            pr = PreemptiveRight::SEER_ROBOT_2;
            log("Preemptive right determined by speed: player1 wins.");
        } else {
             
             
             
             
            const ChanceOption seats[] = {{1, 1}, {0, 1}};
            const int first = battleContext->choose_legacy_slot(seats,
                engine_chance(EngineChanceRule::SpeedTie, 0, -1, -1), ChanceSingleton::ConsumeDraw);
            pr = first == 0 ? PreemptiveRight::SEER_ROBOT_1 : PreemptiveRight::SEER_ROBOT_2;
            log(pr == PreemptiveRight::SEER_ROBOT_1 ? "Preemptive right determined by tie-break: player0 wins."
                                                   : "Preemptive right determined by tie-break: player1 wins.");
        }
    }
    }   
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstActionStart(BattleContext* battleContext) {
    log("Battle: First Action Start.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    overclock_restore_selected_pp(battleContext, first_mover_id);    
     
    battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_ACTION_START);
    stage_action_start_abnormal_damage(battleContext, 1 - first_mover_id);
    settle_staged_action_start_abnormal_damage(battleContext, 1 - first_mover_id);
    if (field_has_on_stage_death(battleContext)) {
        battleContext->currentState = State::BATTLE_FIRST_MOVER_DEATH;
        return;
    }
    if (should_skip_action_flow(battleContext, first_mover_id)) {
         
         
         
         
         
        log("Battle: First mover skips main action flow and jumps to extra-action/death timing.");
        battleContext->currentState = State::BATTLE_FIRST_EXTRA_ACTION;
        return;
    }
    battleContext->generateState();
}

 
 
 
 
 
 
 
void BattleFsm::emit_before_hit_anchor(BattleContext* ctx, int mover_id) {
    if (ctx->ws.before_hit_anchor_fired) {
        return;
    }
    ctx->ws.before_hit_anchor_fired = true;
    ctx->event_center_.emit(
        BattleEvent{EventType::EVENT_BEFORE_SKILL_HIT, mover_id, 1 - mover_id});
    ctx->event_center_.drain(ctx, ctx->roundCount);
}

void BattleFsm::handle_BattleFirstBeforeSkillHit(BattleContext* battleContext) {
    log("Battle: First Before Skill Hit.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    emit_before_hit_anchor(battleContext, first_mover_id);
    battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_BEFORE_SKILL_HIT);
     
     
     
    trait_pre_hit_stat_boost_hook(battleContext, first_mover_id);
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstOnSkillHit(BattleContext* battleContext) {
    log("Battle: First On Skill Hit.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    resolve_skill_execution(battleContext, first_mover_id, State::BATTLE_FIRST_ON_SKILL_HIT);
    keep_hit_levels(battleContext);
    if (battleContext->ws.skill_exec_result[first_mover_id] != SkillExecResult::SKILL_INVALID) {
        run_power_effects(battleContext, first_mover_id, State::BATTLE_FIRST_ON_SKILL_HIT);
         
        trait_contact_poison_hook(battleContext, first_mover_id);
         
        trait_passive_stat_drop_hook(battleContext, first_mover_id);
        anomaly_on_attack_hit_hook(battleContext, first_mover_id);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstSkillEffect(BattleContext* battleContext) {
    log("Battle: First Skill Effect.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    if (battleContext->ws.skill_resolution_flags[first_mover_id].registerSkillEffects) {
        run_power_effects(battleContext, first_mover_id, State::BATTLE_FIRST_SKILL_EFFECT);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstAttackDamage(BattleContext* battleContext) {
    log("Battle: First Attack Damage.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
     
    battleContext->ws.raw_attack_damage[first_mover_id] = 0;
    clear_red_damage_roll(battleContext->ws, first_mover_id);
    if (!battleContext->ws.skill_resolution_flags[first_mover_id].allowAttackDamagePipeline) {
        clear_damage_snapshot(battleContext->pendingDamage);
        clear_damage_snapshot(battleContext->resolvedDamage);
        apply_crit_defense_break(battleContext, first_mover_id);    
         
         
        run_attack_damage_from_invalid_skill(battleContext, first_mover_id);
         
        run_invalid_skill_damage_hooks(battleContext, first_mover_id);
        battleContext->generateState();
        return;
    }

    stage_simple_attack_damage(battleContext, first_mover_id);
     
     
     
    apply_crit_defense_break(battleContext, first_mover_id);
    run_power_effects(battleContext, first_mover_id, State::BATTLE_FIRST_ATTACK_DAMAGE);
    finish_attack_damage(battleContext, first_mover_id);
    if (battleContext->ws.skill_type_view[first_mover_id] != static_cast<int>(SkillType::Attribute)) {
        battleContext->consume_attack_boosts(first_mover_id, BattleContext::BoostConsumption::AfterDamage);
    }
    battleContext->ws.has_attacked[first_mover_id] = true;
    battleContext->ws.skill_used[first_mover_id] = true;
    battleContext->generateState();
}

 
static void emit_attack_resolved(BattleContext* ctx, int mover) {
    if (ctx->ws.skill_exec_result[mover] == SkillExecResult::SKILL_INVALID
        || ctx->ws.skill_type_view[mover] == static_cast<int>(SkillType::Attribute)) {
        return;
    }
    ctx->event_center_.emit(BattleEvent{EventType::EVENT_ATTACK_RESOLVED, mover, 1 - mover});
    ctx->event_center_.drain(ctx, ctx->roundCount);
}

void BattleFsm::handle_BattleFirstAfterAction(BattleContext* battleContext) {
    log("Battle: First After Action.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    emit_attack_resolved(battleContext, first_mover_id);
    battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_AFTER_ACTION);
     
     
    trait_extra_damage_hook(battleContext, first_mover_id);
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstActionEnd(BattleContext* battleContext) {
    log("Battle: First Action End.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
     
    consume_selected_skill_pp(battleContext, first_mover_id);
    battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_ACTION_END);
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstAfterActionEnd(BattleContext* battleContext) {
    log("Battle: First After Action End.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
    battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_AFTER_ACTION_END);
     
     
    battleContext->ws.boost_pierced[0] = battleContext->ws.boost_pierced[1] = false;
    battleContext->ws.hit_levels_set = false;
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstExtraAction(BattleContext* battleContext) {
    log("Battle: First Extra Action.");
    const int first_mover_id = resolve_first_mover_id(battleContext);
     
     
     
     
     
    const bool granted_first =
        battleContext->consume_extra_action_declaration(first_mover_id);
    const bool locked_first = battleContext->cannot_act_round[first_mover_id];
    if (granted_first && !locked_first) {
        battleContext->execute_registered_actions(first_mover_id, State::BATTLE_FIRST_EXTRA_ACTION);
    } else {
        battleContext->passive_effects.execute_at(State::BATTLE_FIRST_EXTRA_ACTION,
                                                  first_mover_id, battleContext);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleFirstMoverDeath(BattleContext* battleContext) {
    log("Battle: First Mover Death.");
    battleContext->execute_registered_actions(-1, State::BATTLE_FIRST_MOVER_DEATH);
     
     
     
    funnel_on_stage_deaths(battleContext, DefeatCause::DAMAGE);
    if (field_has_on_stage_death(battleContext)) {
        log("Battle: Death occurred during first mover flow, skipping second mover flow and round end.");
        battleContext->currentState = State::BATTLE_OLD_ROUND_END_1;
        return;
    }
    battleContext->currentState = State::BATTLE_SECOND_ACTION_START;
}

void BattleFsm::handle_BattleSecondActionStart(BattleContext* battleContext) {
    log("Battle: Second Action Start.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    overclock_restore_selected_pp(battleContext, second_mover_id);    
    battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_ACTION_START);
    stage_action_start_abnormal_damage(battleContext, 1 - second_mover_id);
    settle_staged_action_start_abnormal_damage(battleContext, 1 - second_mover_id);
    if (field_has_on_stage_death(battleContext)) {
        battleContext->currentState = State::BATTLE_SECOND_MOVER_DEATH;
        return;
    }
    if (should_skip_action_flow(battleContext, second_mover_id)) {
         
         
        log("Battle: Second mover skips main action flow and jumps to extra-action/death timing.");
        battleContext->currentState = State::BATTLE_SECOND_EXTRA_ACTION;
        return;
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondBeforeSkillHit(BattleContext* battleContext) {
    log("Battle: Second Before Skill Hit.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    emit_before_hit_anchor(battleContext, second_mover_id);
    battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_BEFORE_SKILL_HIT);
     
    trait_pre_hit_stat_boost_hook(battleContext, second_mover_id);
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondOnSkillHit(BattleContext* battleContext) {
    log("Battle: Second On Skill Hit.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    resolve_skill_execution(battleContext, second_mover_id, State::BATTLE_SECOND_ON_SKILL_HIT);
    keep_hit_levels(battleContext);
    if (battleContext->ws.skill_exec_result[second_mover_id] != SkillExecResult::SKILL_INVALID) {
        run_power_effects(battleContext, second_mover_id, State::BATTLE_SECOND_ON_SKILL_HIT);
         
        trait_contact_poison_hook(battleContext, second_mover_id);
         
        trait_passive_stat_drop_hook(battleContext, second_mover_id);
        anomaly_on_attack_hit_hook(battleContext, second_mover_id);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondSkillEffect(BattleContext* battleContext) {
    log("Battle: Second Skill Effect.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    if (battleContext->ws.skill_resolution_flags[second_mover_id].registerSkillEffects) {
        run_power_effects(battleContext, second_mover_id, State::BATTLE_SECOND_SKILL_EFFECT);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondAttackDamage(BattleContext* battleContext) {
    log("Battle: Second Attack Damage.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
     
    battleContext->ws.raw_attack_damage[second_mover_id] = 0;
    clear_red_damage_roll(battleContext->ws, second_mover_id);
    if (!battleContext->ws.skill_resolution_flags[second_mover_id].allowAttackDamagePipeline) {
        log("Second mover's skill does not allow attack damage pipeline, skipping damage stage.");
        clear_damage_snapshot(battleContext->pendingDamage);
        clear_damage_snapshot(battleContext->resolvedDamage);
        apply_crit_defense_break(battleContext, second_mover_id);    
         
        run_attack_damage_from_invalid_skill(battleContext, second_mover_id);
         
        run_invalid_skill_damage_hooks(battleContext, second_mover_id);
        battleContext->generateState();
        return;
    }

    stage_simple_attack_damage(battleContext, second_mover_id);
     
    apply_crit_defense_break(battleContext, second_mover_id);
    run_power_effects(battleContext, second_mover_id, State::BATTLE_SECOND_ATTACK_DAMAGE);
    finish_attack_damage(battleContext, second_mover_id);
    if (battleContext->ws.skill_type_view[second_mover_id] != static_cast<int>(SkillType::Attribute)) {
        battleContext->consume_attack_boosts(second_mover_id, BattleContext::BoostConsumption::AfterDamage);
    }
    battleContext->ws.has_attacked[second_mover_id] = true;
    battleContext->ws.skill_used[second_mover_id] = true;
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondAfterAction(BattleContext* battleContext) {
    log("Battle: Second After Action.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    emit_attack_resolved(battleContext, second_mover_id);
    battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_AFTER_ACTION);
     
     
    trait_extra_damage_hook(battleContext, second_mover_id);
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondActionEnd(BattleContext* battleContext) {
    log("Battle: Second Action End.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
     
    consume_selected_skill_pp(battleContext, second_mover_id);
    battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_ACTION_END);
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondAfterActionEnd(BattleContext* battleContext) {
    log("Battle: Second After Action End.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
    battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_AFTER_ACTION_END);
     
    battleContext->ws.boost_pierced[0] = battleContext->ws.boost_pierced[1] = false;
    battleContext->ws.hit_levels_set = false;
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondExtraAction(BattleContext* battleContext) {
    log("Battle: Second Extra Action.");
    const int second_mover_id = resolve_second_mover_id(battleContext);
     
    if (battleContext->cannot_act_round[second_mover_id]) {
        battleContext->ws.extra_action_pending[second_mover_id] = false;
        battleContext->generateState();
        return;
    }
    const bool granted_second =
        battleContext->consume_extra_action_declaration(second_mover_id);
    const bool locked_second = battleContext->cannot_act_round[second_mover_id];
    if (granted_second && !locked_second) {
        battleContext->execute_registered_actions(second_mover_id, State::BATTLE_SECOND_EXTRA_ACTION);
    } else {
        battleContext->passive_effects.execute_at(State::BATTLE_SECOND_EXTRA_ACTION,
                                                  second_mover_id, battleContext);
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleRoundEnd(BattleContext* battleContext) {
    log("Battle: Round End.");
     
    const int first = resolve_first_mover_id(battleContext);
    battleContext->execute_registered_actions(first, State::BATTLE_ROUND_END);
    battleContext->execute_registered_actions(1 - first, State::BATTLE_ROUND_END);
    battleContext->generateState();
}

void BattleFsm::handle_BattleSecondMoverDeath(BattleContext* battleContext) {
    log("Battle: Second Mover Death.");
    battleContext->execute_registered_actions(-1, State::BATTLE_SECOND_MOVER_DEATH);
     
    funnel_on_stage_deaths(battleContext, DefeatCause::DAMAGE);
    battleContext->generateState();
}

void BattleFsm::handle_BattleOldRoundEnd1(BattleContext* battleContext) {
    log("Battle: Old Round End 1.");
    battleContext->execute_registered_actions(-1, State::BATTLE_OLD_ROUND_END_1);
    battleContext->generateState();
}

void BattleFsm::handle_BattleRoundReductionAllRoundMinus(BattleContext* battleContext) {
    log("Battle: Round Reduction All Round Minus.");
     
    battleContext->execute_registered_actions(-1, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS);
     
     
     
     
     
     
     
    tick_abnormal_statuses(battleContext, battleContext->host_side);
    tick_abnormal_statuses(battleContext, battleContext->challenger_side());
     
    battleContext->rule_center_.tick_rounds(battleContext->roundCount);
     
    battleContext->cleanup_expired_effects();
    battleContext->generateState();
}

void BattleFsm::handle_BattleRoundReductionNewRoundEnd(BattleContext* battleContext) {
    log("Battle: Round Reduction New Round End.");
    battleContext->execute_registered_actions(-1, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END);
    battleContext->generateState();
}

void BattleFsm::handle_BattleOldRoundEnd2(BattleContext* battleContext) {
    log("Battle: Old Round End 2.");
    battleContext->execute_registered_actions(-1, State::BATTLE_OLD_ROUND_END_2);
    battleContext->generateState();
}

void BattleFsm::handle_BattleDeathTiming(BattleContext* battleContext) {
    log("Battle: Death Timing.");
    battleContext->execute_registered_actions(-1, State::BATTLE_DEATH_TIMING);
    protect_mutual_ko(battleContext, resolve_first_mover_id(battleContext));
     
     
    funnel_on_stage_deaths(battleContext, DefeatCause::EFFECT);
    battleContext->generateState();
}

void BattleFsm::handle_BattleDefeatStatus(BattleContext* battleContext) {
    log("Battle: Defeat Status.");
    battleContext->execute_registered_actions(-1, State::BATTLE_DEFEAT_STATUS);
    battleContext->generateState();
}

void BattleFsm::handle_BattleOpponentDefeatStatus(BattleContext* battleContext) {
    log("Battle: Opponent Defeat Status.");
    battleContext->execute_registered_actions(-1, State::BATTLE_OPPONENT_DEFEAT_STATUS);
    battleContext->generateState();
}

void BattleFsm::handle_BattleNewDefeatMechanism(BattleContext* battleContext) {
    log("Battle: New Defeat Mechanism.");
    battleContext->execute_registered_actions(-1, State::BATTLE_NEW_DEFEAT_MECHANISM);
     
    for (int side : {0, 1}) {
        const int slot = battleContext->on_stage[side];
        if (slot >= 0 && slot < 6 && !battleContext->pet_death_notified[side][slot]
            && !battleContext->is_vanished(side, slot) && battleContext->getPet(side).hp <= 0)
            battleContext->getPet(side).hp = 1;
    }
    battleContext->generateState();
}

void BattleFsm::handle_OperationProtectionMechanism2(BattleContext* battleContext) {
    log("Operation: Protection Mechanism 2.");
    battleContext->execute_registered_actions(-1, State::OPERATION_PROTECTION_MECHANISM_2);
    battleContext->generateState();
}

void BattleFsm::handle_BattleAfterDefeated(BattleContext* battleContext) {
    log("Battle: After Defeated.");
    battleContext->execute_registered_actions(-1, State::BATTLE_AFTER_DEFEATED);

    const bool dead0 = battleContext->seerRobot[0].elfPets[battleContext->on_stage[0]].hp <= 0;
    const bool dead1 = battleContext->seerRobot[1].elfPets[battleContext->on_stage[1]].hp <= 0;

     
     
     
     
     
     
     
    sync_pending_deaths(battleContext);

     
     
     
    evaluate_battle_end(battleContext);
    if (battleContext->currentState == State::FINISHED) {
        return;
    }

    if (!dead0 && !dead1) {
        battleContext->currentState = State::BATTLE_AFTER_DEFEATING_OPPONENT;
        return;
    }

    battleContext->set_current_player(dead0 ? 0 : 1);
    battleContext->generateState();
}

void BattleFsm::handle_ChooseAfterDeath(BattleContext* battleContext) {
    log("Battle: Choose After Death.");
     
     
     
     
     
     
     
     
     
    const bool dead0 = battleContext->seerRobot[0].elfPets[battleContext->on_stage[0]].hp <= 0;
    const bool dead1 = battleContext->seerRobot[1].elfPets[battleContext->on_stage[1]].hp <= 0;
    if (!dead0 && !dead1) {
        log("Death switch cancelled: both on-stage pets alive again (revival reversed a "
            "pending switch). Advancing.");
        battleContext->generateState();
        return;
    }
    if (battleContext->m_buffer.size() < 4 * sizeof(int)) {
        battleContext->m_buffer.clear();
        battleContext->is_empty = true;
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: invalid input length\n",
            battleContext, this);
        return;
    }

    int buf[4] = {0};
    memcpy(buf, battleContext->m_buffer.data(), 4 * sizeof(int));
    battleContext->m_buffer.clear();
    battleContext->is_empty = true;

    if (buf[0] < 0 || buf[0] >= 2) {
        battleContext->control_block_->async_write(
            battleContext->current_player_id_, "Error: invalid player id\n", battleContext, this);
        return;
    }
    if (buf[3] == 1) {
        battleContext->control_block_->async_write(
            battleContext->current_player_id_, "Error: invalid death switch input\n", battleContext, this);
        return;
    }
    if (static_cast<ActionType>(buf[1]) != ActionType::CHOOSE_PET) {
        battleContext->control_block_->async_write(
            battleContext->current_player_id_,
            "Error: must choose pet\n",
            battleContext, this);
        return;
    }
    const int actor = buf[0];
    const int target = buf[2];
    const int current = battleContext->on_stage[actor];
    if (current < 0 || current >= 6 || target < 0 || target >= 6 || target == current ||
        battleContext->seerRobot[actor].elfPets[current].hp > 0 ||
        battleContext->seerRobot[actor].elfPets[target].hp <= 0) {
        battleContext->control_block_->async_write(
            actor, "Error: invalid death replacement\n", battleContext, this);
        return;
    }
     
     
     
    if (dead0 && dead1) {
        const int first = 1 - actor;
        auto& chosen = battleContext->deferred_switch_slot;
        if (chosen[actor] >= 0) {
            battleContext->control_block_->async_write(
                actor, "Error: death replacement already submitted\n", battleContext, this);
            return;
        }
        if (chosen[first] < 0) {
            chosen[actor] = target;
            battleContext->set_current_player(first);
            return;
        }
        const int slot = chosen[first];
        chosen[first] = -1;
        operation(battleContext, first, ActionType::CHOOSE_PET, slot,  true);
        operation(battleContext, actor, ActionType::CHOOSE_PET, target,  true);
        place_switch(battleContext, first, slot);
        place_switch(battleContext, actor, target);
        for (int side : {first, actor}) {
            if (battleContext->getPet(side).hp > 0)
                enter_switch(battleContext, side, SwitchCause::DEATH);
        }
         
        battleContext->generateState();
        return;
    }
     
    operation(battleContext, actor, ActionType::CHOOSE_PET, target,  true);
     
    perform_switch(battleContext, buf[0], buf[2], SwitchCause::DEATH);
     
     
     
     
    const int other_side = 1 - buf[0];
    const int other_slot = battleContext->on_stage[other_side];
    if (other_slot >= 0 && other_slot < 6
        && battleContext->seerRobot[other_side].elfPets[other_slot].hp <= 0) {
        bool other_has_alive = false;
        for (int i = 0; i < 6; ++i) {
            if (battleContext->seerRobot[other_side].elfPets[i].hp > 0) {
                other_has_alive = true;
                break;
            }
        }
        if (other_has_alive) {
            battleContext->set_current_player(other_side);
            return;    
        }
        battleContext->finish_battle();
        return;
    }
    battleContext->generateState();
}

void BattleFsm::handle_BattleAfterDefeatingOpponent(BattleContext* battleContext) {
    log("Battle: After Defeating Opponent.");
    battleContext->execute_registered_actions(-1, State::BATTLE_AFTER_DEFEATING_OPPONENT);
    battleContext->generateState();
}

void BattleFsm::handle_BattleRoundCompletion(BattleContext* battleContext) {
     
     
    battleContext->prev_round_preemptive_right = battleContext->preemptive_right;
     
    battleContext->cannot_act_round[0] = false;
    battleContext->cannot_act_round[1] = false;
    log("Battle: Round Completion.");
    battleContext->execute_registered_actions(-1, State::BATTLE_ROUND_COMPLETION);
    battleContext->advanceRound();
    battleContext->reset_operation_collection();
    battleContext->roundChoice[0][0] = -1;
    battleContext->roundChoice[0][1] = -1;
    battleContext->roundChoice[1][0] = -1;
    battleContext->roundChoice[1][1] = -1;
    battleContext->deferred_switch_slot[0] = -1;
    battleContext->deferred_switch_slot[1] = -1;
    battleContext->set_current_player(0);

     
     
     
    if (battleContext->max_rounds > 0
        && battleContext->roundCount >= battleContext->max_rounds) {
        battleContext->finish_battle();
        return;
    }

     
     
     
    battleContext->execute_updater_actions();

    battleContext->currentState = State::OPERATION_CHOOSE_SKILL_MEDICAMENT;
}

void BattleFsm::handle_Finished(BattleContext* battleContext) {
    log("Battle: Finished.");
}
