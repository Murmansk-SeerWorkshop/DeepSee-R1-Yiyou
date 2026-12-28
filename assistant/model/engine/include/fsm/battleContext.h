#ifndef __battleContext_H
#define __battleContext_H

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <cstdio>
#include <vector>
#include <any>
#include <functional>
#include <array>
#include <map>
#include <algorithm>
#include <mutex>
#include <initializer_list>
#include <optional>
#include <span>
#include <utils/sbs_rand.h>

#include <abnormal-system/abnormal-types.h>
#include <entities/seer-robot.h>
#include <fsm/battleWorkspace.h>
#include <effects/continuousEffect.h>
#include <effects/timed_bucket.h>
#include <effects/rule_center.h>
#include <effects/event_center.h>
#include <effects/damage_pipeline.h>
#include <effects/pink_damage_pipeline.h>
#include <effects/trait_state.h>
#include <effects/common_trait_effects.h>
#include <effects/spirit_lifecycle.h>
#include <effects/state_tape.h>
#include <entities/soul_mark.h>
#include <fsm/state.h>
#include <fsm/binary_chance.h>

 
 
 
 
 
#ifdef SBS_FUZZ_AUDIT
#include <cstdio>
#include <cstddef>
struct AbAuditEntry {
    const void* ctx;
    int op;         
    int owner;
    int size;
    const void* data;
    unsigned seq = 0;    
};
struct AbAuditRing {
    AbAuditEntry ring[128];
    int idx = 0;
};
inline AbAuditRing& ab_audit_ring() {
    static AbAuditRing r;    
    return r;
}
inline void ab_audit(const void* ctx, int op, int owner, std::size_t size,
                     const void* data) {
    AbAuditRing& r = ab_audit_ring();
    r.ring[r.idx % 128] =
        AbAuditEntry{ctx, op, owner, static_cast<int>(size), data,
                     static_cast<unsigned>(r.idx)};
    ++r.idx;    
}
inline void ab_audit_dump() {
     
    const AbAuditRing& r = ab_audit_ring();
    const int n = r.idx < 128 ? r.idx : 128;
    std::fprintf(stderr, "[AB-AUDIT] last %d (op: 0=grant 1=consume 2=stage)\n", n);
    for (int k = n - 1; k >= 0; --k) {
        const AbAuditEntry& e = r.ring[(r.idx - 1 - k + 128000) % 128];
        std::fprintf(stderr, "[AB-AUDIT]   seq=%u ctx=%p op=%d owner=%d size=%d data=%p\n",
                     e.seq, e.ctx, e.op, e.owner, e.size, e.data);
    }
}
#else
inline void ab_audit(const void*, int, int, std::size_t, const void*) {}
inline void ab_audit_dump() {}
#endif


 
class BattleFsm;
class IControlBlock;

enum class EffectContainer {
    Skill,
    SoulMark,
    Set,
};


 
 
 
class BattleContext {
private:
     
    SbsRng rng_;

public:
     
    const SbsRng& rng() const noexcept { return rng_; }
     
    int choose_weighted(std::span<const ChanceOption> options, ChancePoint& site,
                        ChanceSingleton singleton = ChanceSingleton::SkipDraw,
                        ChanceDraw draw = ChanceDraw::Uniform);
    bool roll_binary_percent(int percent, BinaryChancePoint& site,
                             ChanceSiteKind kind = ChanceSiteKind::ParsedPercent);
    bool roll_legacy_gate(int pass, int total, ChancePoint site, ChanceSingleton singleton);
    int choose_legacy_range(int low, int high, ChancePoint site, ChanceSingleton singleton);
    int choose_legacy_slot(std::span<const ChanceOption> options, ChancePoint site, ChanceSingleton singleton);
    int choose_legacy_rejection_slot(std::span<const ChanceOption> options, ChancePoint site);
     
    int sample_weighted(std::span<const ChanceOption> options,
                        ChanceSingleton singleton = ChanceSingleton::SkipDraw,
                        ChanceDraw draw = ChanceDraw::Uniform);
    bool sample_percent(int percent);
    int sample_legacy_range(int low, int high, ChanceSingleton singleton);
    int sample_red_damage_variance() noexcept;
     
    void seed_rng(unsigned int seed) noexcept { rng_.seed(seed); }

private:
    enum class ChanceTicket { Semantic, SampleOnly };
    std::uint32_t draw_chance_ticket(ChanceTicket ticket) noexcept;
    int choose_weighted_impl(std::span<const ChanceOption> options, ChancePoint* site,
                             ChanceSingleton singleton, ChanceDraw draw);
    void latch_chance_error() noexcept;

public:
     
    SeerRobot seerRobot[2];
    int on_stage[2];
    int roundCount;          
    unsigned int uuid;
    State currentState;
    BattleFsm* m_fsm;

     
    BattleWorkspace ws;

     
     
     
     
     
    std::array<std::array<int, kOfficialAbnormalStatusSlotCount>, 2> abnormal_status_end_round{};

     
     
     
     
    int anomaly_duration_cap[2]{0, 0};

     
     
     
     
     
     
     
    int anomaly_resist_low_penalty[2][6]{};


     
     
     

     
     
     
    int round_effect_valid_id[2]{1, 1};   

     
     
     
     
    int watcher_valid_id[2]{1, 1};

     
     
     
     
     
     
    int pipeline_valid_id[2]{1, 1};

     
     
     
    EventCenter event_center_;

     
     
     
     
    StateTape tape_;

    void enable_tape(bool on) {
        tape_.set_enabled(on);
         
        event_center_.set_delivery_sink(tape_.event_sink());
    }

     
     
     
     
    RuleCenter rule_center_;

     
     
     
    DamagePipeline damage_pipeline_;

     
     
     
    PinkDamagePipeline pink_damage_pipeline_;

     
     
     
     
    TraitState trait_state_[2];

     
     
     
     
    std::map<int, std::any> plugin_storage;

     
     
     
     
     
    struct AnomalyViewEntry {
        int effect_id = 0;
        int side = 0;
        int layers = 0;
    };
    std::vector<AnomalyViewEntry> anomaly_view_layers;

     
     
     
     
     
    PreemptiveRight prev_round_preemptive_right = PreemptiveRight::NONE;

     
     
     
     
     
     
     
    struct EffectArgFault {
        int effect_id = 0;           
        int state = 0;               
        int round = 0;               
        std::vector<int> int_args;   
        std::string note;            
    };
    std::vector<EffectArgFault> effect_arg_faults;
    bool effect_arg_faulted = false;    
    bool effect_arg_fail_fast = false;  
    std::size_t effect_arg_reported_ = 0;    
     
     
     
    static constexpr std::size_t kEffectArgFaultCap = 200;
    std::size_t effect_arg_faults_suppressed = 0;    
    void report_effect_arg_fault(int effect_id, const int* args, int count,
                                 std::string note) {
        effect_arg_faulted = true;
        if (effect_arg_faults.size() >= kEffectArgFaultCap) {
            ++effect_arg_faults_suppressed;
            return;
        }
        EffectArgFault f;
        f.effect_id = effect_id;
        f.state = static_cast<int>(currentState);
        f.round = roundCount;
        if (args != nullptr && count > 0) {
            f.int_args.assign(args, args + count);
        }
        f.note = std::move(note);
        effect_arg_faults.push_back(std::move(f));
    }
     
     
    int drain_effect_arg_faults() {
        const std::size_t reported = effect_arg_reported_;
        if (effect_arg_faults.size() <= reported) {
            return 0;
        }
        for (std::size_t i = reported; i < effect_arg_faults.size(); ++i) {
            const EffectArgFault& f = effect_arg_faults[i];
            std::fprintf(stderr,
                         "[EFFECT-ARG-FAULT] effect=%d state=%d(round %d) int_count=%zu"
                         " args=[%s] note: %s\n",
                         f.effect_id, f.state, f.round, f.int_args.size(),
                         [&] {
                             std::string s;
                             for (std::size_t k = 0; k < f.int_args.size(); ++k) {
                                 s += std::to_string(f.int_args[k]);
                                 if (k + 1 < f.int_args.size()) s += ',';
                             }
                             return s;
                         }().c_str(),
                         f.note.c_str());
        }
        const int fresh = static_cast<int>(effect_arg_faults.size() - reported);
        effect_arg_reported_ = effect_arg_faults.size();
        if (effect_arg_faults_suppressed > 0) {
            std::fprintf(stderr,
                         "[EFFECT-ARG-FAULT] …另有 %zu 条登记因超过上限 %zu 条被省略"
                         "（粘性标志已置，效果在本局继续静默跳过）\n",
                         effect_arg_faults_suppressed, kEffectArgFaultCap);
        }
        if (effect_arg_fail_fast) {
            std::fprintf(stderr,
                         "[EFFECT-ARG-FAULT] fail_fast: 对局在时点跳转检查点终止"
                         "（state=%d round=%d，累计 %zu 条）\n",
                         static_cast<int>(currentState), roundCount, effect_arg_faults.size());
            currentState = State::FINISHED;
        }
        return fresh;
    }


     
     
     
     
     
     
    std::vector<std::function<bool(BattleContext*, int attacker)>> invalid_skill_damage_hooks;

     
     
     
     
     
     
     
     
    bool hp_zero_converted[2]{false, false};

     
     
     
     
     
     
    int skill_use_seq[2]{0, 0};

     


    void set_hp_zero_conversion(int target_side, bool converted) {
        if (target_side < 0 || target_side > 1) {
            return;
        }
        hp_zero_converted[target_side] = converted;
    }

     
     
         
     
    enum class BoostConsumption { AfterDamage, OnDeclaration };
    enum class BoostStage { Formula, General, Late };
    struct AttackDamageBoost {
        int source_effect_id = -1;
        int remaining = 0;    
        int pct = 0;          
        BoostConsumption consumption = BoostConsumption::AfterDamage;
        BoostStage stage = BoostStage::Formula;
    };
    std::vector<AttackDamageBoost> attack_boost_grants[2];   

     
     
     
    bool crit_happened[2]{};

     
    bool force_execute_on_pp0[2]{};   
    bool ignore_pp[2]{};              
    bool pp_reverse[2]{};             
     
     
     
     
     
    int pp_retain_pet[2][6]{};

     
     
     
     
    bool cannot_act_round[2]{};

     
     
     
    struct HpConsumeMark {
        int marker_side = -1;         
        int marker_slot = -1;
        int target_side = -1;         
        int target_slot = -1;
        int last_settled_round = -1;  
    };
    std::vector<HpConsumeMark> hp_consume_marks;

     
     
     
     
     
    SkillReplaceSource pending_skill_replacement[2];

     
     
     
     
    int elf_element_view[2][2]{};               
    int elf_element_view_bound_slot[2]{-1, -1};   

     
     
     
     
    int  pink_reduce_pct[2]{};  
     
     
     
     
     
    int  heal_mod_pct[2]{};     

     
    std::array<std::map<int, int>, 2> anomaly_conversion;   

     
     
     
    static constexpr int kAbilityLevelSlotCount = 6;    
    int ability_levels[2][kAbilityLevelSlotCount]{};

     
     
    static_assert(kSampleLevelSlots == kAbilityLevelSlotCount,
                  "state_tape.h 的 kSampleLevelSlots 必须与 kAbilityLevelSlotCount 一致");

    int& ability_level(int side, int stat) { return ability_levels[side][stat]; }
    int ability_level(int side, int stat) const { return ability_levels[side][stat]; }

     
     
     
     
     
    FaithTarget faith_target(int side) const {
        if (side < 0 || side > 1) {
            return FaithTarget{};
        }
        const ElfPet& pet =
            seerRobot[side].elfPets[on_stage[side]];
        const auto it = pet.soulmark_storage.find(kFaithTargetStorageKey);
        if (it == pet.soulmark_storage.end()) {
            return FaithTarget{};
        }
        const FaithTarget* t = std::any_cast<FaithTarget>(&it->second);
        return t ? *t : FaithTarget{};
    }

     

    void set_faith_target(int side, int target_side, int target_slot) {
        if (side < 0 || side > 1) {
            return;
        }
        seerRobot[side].elfPets[on_stage[side]].soulmark_storage[kFaithTargetStorageKey] =
            FaithTarget{target_side, target_slot};
    }

     
    bool opponent_is_faith_target(int side) const {
        if (side < 0 || side > 1) {
            return false;
        }
        const FaithTarget t = faith_target(side);
        const int opp = 1 - side;
        return t.side == opp && t.slot >= 0 && t.slot == on_stage[opp];
    }

     
     
     
     
     
     
    int executing_skill_slot(int robotId) const {
        if (robotId < 0 || robotId > 1) {
            return -1;
        }
        const SkillReplaceSource* carriers[2] = {&pending_skill_replacement[robotId],
                                                &ws.skill_effect_source[robotId]};
        for (const SkillReplaceSource* src : carriers) {
            if (src->active && src->slot >= 0 && src->slot < 5) {
                return src->slot;
            }
        }
        const int chosen = roundChoice[robotId][1];
        return (chosen >= 0 && chosen < 5) ? chosen : -1;
    }
     
    void clear_ability_levels(int side) {
        if (side < 0 || side > 1) {
            return;
        }
        for (int i = 0; i < kAbilityLevelSlotCount; ++i) {
            ability_levels[side][i] = 0;
            ws.view_levels[side][i] = 0;
        }
    }

     
     
     
    bool block_offstage_to_onstage = false;

     
     
    bool pet_death_notified[2][6]{};

     
     
     
     
     
    bool is_death_registered(int side, int slot) const {
        return side >= 0 && side <= 1 && slot >= 0 && slot < 6 && pet_death_notified[side][slot];
    }

     
     
     
     
     
    std::vector<DeathInterceptor> death_interceptors;

     
     
     
     
    std::vector<ExtraSpirit> extra_spirits[2];

     
     
     
    bool is_boss_challenge = false;
     
     
    bool is_pvp_battle = false;
    bool standby_initialized = false;
    std::array<int, 6> standby_pet_ids[2]{};
    std::array<bool, 6> standby_is_spirit_king[2]{};    
    std::array<bool, 6> standby_hp_consume_kit[2]{};    
     
     
    int prev_on_stage_slot[2] = {-1, -1};
    std::array<int, 2> prev_on_stage_elem[2]{};    

     
     
     
     
     
     
    int last_damage_actor[2][6]{};
     
    int active_soul_slot[2]{-1, -1};
    int damage_source_slot(int actor) const {
        if (actor < 0 || actor > 1) return -1;
        return active_soul_slot[actor] >= 0 ? active_soul_slot[actor] : on_stage[actor];
    }

     
     
     
     
     
     
     
     
    struct LastLandedHit {
        int actor = -1;
        int amount = 0;
        int kind = -1;
        bool valid = false;
        int actor_slot = -1;
         
        int state = -1;
         
         
        int skill_damage_round = -1;
        int round = -1;
        int round_skill_damage = 0;
    };
    LastLandedHit last_landed_hit[2][6]{};

     
     
     
    TimedBucket skills_effects;

     
     
    TimedBucket soul_mark_effects;

     
     
     
    TimedBucket suit_effects;

     
     
     
     
     
     
    TimedBucket passive_effects;

     
     
     
    std::array<std::vector<int>, 2> worn_equipment{};
    std::array<std::vector<int>, 2> active_suits{};
    std::array<std::array<int, 6>, 2> equip_stat_flat{};
    std::array<std::array<int, 6>, 2> equip_stat_pct{};


     
     
     
    TimedBucket updater_effects;



     
    std::vector<char> m_buffer;
    bool is_empty = true;

     
     
    std::mutex run_mutex;

     
    bool debug_step_mode = false;                        
    std::unordered_set<int> breakpoints;                 

     
    IControlBlock* control_block_;
    int current_player_id_;   

     
    std::string operation_log_;
    std::string moves_log_;

     
     
    std::array<bool, 2> operation_collected{};

     
    static constexpr int MAX_ATTEMPTS = 3;
    int failed_attempts;

     
    int (&roundChoice)[2][2];
    int (&lastActionType)[2];
    int (&lastActionIndex)[2];
    PreemptiveRight& preemptive_right;
    int (&damage_reduce_flat)[2][4];
    int (&damage_reduce_add)[2][4];
    int (&damage_reduce_mul)[2][4];
    int (&damage_add_extra_mul)[2][4];
    DamageSnapshot& pendingDamage;
    DamageSnapshot& resolvedDamage;
    PinkDamageResolved& resolvedPink;

     
     
    BattleContext(IControlBlock* control_block, const SeerRobot robots[],
                  bool pvp_battle = false, std::optional<unsigned int> seed = std::nullopt);
    BattleContext() = delete;
    BattleContext(const BattleContext&) = delete;
    ~BattleContext();

     
    void init_battle();

     
    bool need_input() const;
    void generateState();
    void back_to_last_state();

     
     
     
    int max_rounds = 0;
     
     
     
    bool finish_flag = false;
     
     
     
    int finish_alive_snapshot[2] = {-1, -1};
     
     
     
     
     
     
     
    bool settlement_treated_alive[2][6]{};
     
    std::function<void(BattleContext&)> on_finish;
     
    void finish_battle();
     
     
     
    int settlement_alive_count(int side) const;

     
    void resetWorkspace() { ws.reset(); }

     
    void clear_on_stage_abnormal_statuses(int robotId);
    void clear_all_on_stage_abnormal_statuses();
    void set_abnormal_status_end_round(int robotId, int statusId, int endRound);

     
     
     
     
     
     
     
    bool anomaly_rounds_frozen[2]{};

    void set_anomaly_rounds_frozen(int side, bool frozen) {
        if (side < 0 || side > 1) {
            return;
        }
        anomaly_rounds_frozen[side] = frozen;
    }

    bool is_anomaly_rounds_frozen(int side) const {
        return side >= 0 && side <= 1 && anomaly_rounds_frozen[side];
    }
    void apply_abnormal_status_for_rounds(int robotId, int statusId, int durationRounds);
    int get_abnormal_status_end_round(int robotId, int statusId) const;
    bool has_active_abnormal_status(int robotId, int statusId) const;

     
     
     
    bool has_any_active_abnormal_status(int robotId) const {
        if (robotId < 0 || robotId > 1) {
            return false;
        }
        for (int statusId = 0; statusId < kOfficialAbnormalStatusSlotCount; ++statusId) {
            if (roundCount < abnormal_status_end_round[robotId][statusId]) {
                return true;
            }
        }
        return false;
    }

     
    void registerEffect(State trigger, int owner, std::unique_ptr<ContinuousEffect> effect,
                        EffectContainer container = EffectContainer::Skill);

     
    void execute_registered_actions(int robotId, State state);

     
    void execute_updater_actions() {
        updater_effects.execute_at(State::BATTLE_ROUND_COMPLETION, 0, this);
        updater_effects.execute_at(State::BATTLE_ROUND_COMPLETION, 1, this);
    }

     
    void advanceRound();

     
     
     
    int grant_penetration(int owner, int level, bool ignore_attack_immunity,
                          bool ignore_damage_limit, int counts, int rounds,
                          RuleCategory gate,
                          EffectScope scope = EffectScope::ON_STAGE,
                          int source_effect_id = -1) {
        if (owner < 0 || owner > 1) {
            return -1;
        }
        return rule_center_.grant_penetrate(owner, gate, owner, level, ignore_attack_immunity,
                                            ignore_damage_limit, counts, rounds,
                                            round_effect_start_round(owner, rounds),
                                            scope, source_effect_id,
                                            round_effect_valid_id[owner]);
    }

     
     
     
     
     
     
    int grant_armor_suppress(int source, int target, int source_effect_id,
                             std::function<bool(BattleContext*, int, int, bool)> condition) {
        if (source < 0 || source > 1) {
            return -1;
        }
        return rule_center_.grant_armor_suppress(source, target, source_effect_id,
                                                 std::move(condition));
    }

     
     
    void consume_penetration_grants_after_attack(int owner) {        if (owner < 0 || owner > 1) {
            return;
        }
        rule_center_.consume_penetrate(owner, RuleCategory::PENETRATE_ATTACK, roundCount);
    }

     
     
    void grant_attack_boost(int owner, int source_effect_id, int count, int pct,
                            BoostConsumption consumption = BoostConsumption::AfterDamage,
                            BoostStage stage = BoostStage::Formula) {
        if (owner < 0 || owner > 1 || count <= 0 || pct <= 0) {
            return;
        }
        attack_boost_grants[owner].push_back(AttackDamageBoost{source_effect_id, count, pct, consumption, stage});
        ab_audit(this, 0, owner, attack_boost_grants[owner].size(),
                 attack_boost_grants[owner].data());
    }

     
    void consume_attack_boosts(int owner, BoostConsumption phase) {
        if (owner < 0 || owner > 1) {
            return;
        }
        auto& grants = attack_boost_grants[owner];
        ab_audit(this, 1, owner, grants.size(), grants.data());
        for (auto it = grants.begin(); it != grants.end();) {
            if (it->consumption != phase) {
                ++it;
                continue;
            }
            --it->remaining;
            if (it->remaining <= 0) {
                it = grants.erase(it);
            } else {
                ++it;
            }
        }
    }

     
     
     
     
     
    void grant_skill_invalid(int source, int target, int source_slot, int effect_id,
                             SealKind kind, int counts, int rounds, bool penetrable,
                             EffectScope scope = EffectScope::ON_STAGE,
                             EffectWindowKind window = EffectWindowKind::InRounds) {
        if (source < 0 || source > 1 || target < 0 || target > 1) {
            return;
        }
         
        rule_center_.grant_seal(source, source_slot, effect_id, target, kind, counts,
                                rounds, penetrable, scope,  nullptr,
                                round_effect_valid_id[source], false,
                                round_effect_start_round(source, rounds, window));
    }

     
     
     
     
    int grant_potion_backlash(int source, int source_effect_id, int target,
                              int rounds, EffectScope scope = EffectScope::ON_STAGE) {
        if (source < 0 || source > 1 || target < 0 || target > 1) {
            return 0;
        }
        return rule_center_.grant_potion_backlash(source, source_effect_id, target, rounds,
                                                  round_effect_start_round(source, rounds, EffectWindowKind::NextRounds), scope,
                                                  round_effect_valid_id[source]);
    }
    void revoke_potion_backlash(int source_id) {
        if (source_id > 0) {
            rule_center_.revoke(source_id);
        }
    }
    bool has_potion_backlash(int target) const {
        return rule_center_.has_potion_backlash(target, roundCount);
    }

     
     
     
     
     
     
     
     
     
    void sync_damage_resist_view(int owner) {
        if (owner < 0 || owner > 1) {
            return;
        }
        const ElfPet& pet = seerRobot[owner].elfPets[on_stage[owner]];
        const int slot = on_stage[owner];
        ws.base_resist_pct[owner][0] = pet.damage_resist.crit_pct;
        ws.base_resist_pct[owner][1] = pet.damage_resist.fixed_pct;
        ws.base_resist_pct[owner][2] = pet.damage_resist.percent_pct;
        for (int k = 0; k < 3; ++k) {
            const int merged = ws.base_resist_pct[owner][k]
                + ws.resist_mid_pct[owner][slot][k]
                + ws.resist_top_pct[owner][slot][k];
            const int eff = std::clamp(merged, 0, 100);
            if (k == 0) {
                ws.eff_crit_resist_pct[owner] = eff;
            } else if (k == 1) {
                ws.eff_fixed_resist_pct[owner] = eff;
            } else {
                ws.eff_percent_resist_pct[owner] = eff;
            }
        }
    }

    void sync_damage_resist_view_all() {
        sync_damage_resist_view(0);
        sync_damage_resist_view(1);
    }

     
     
     
     
    enum class ResistLayer { SoulMark = 0, Temp = 1 };

     
     
     
     
     
     
    void add_resist_boost(int owner, int slot, ResistLayer layer,
                          int crit, int fixed, int percent) {
        if (owner < 0 || owner > 1 || slot < 0 || slot >= 6) {
            return;
        }
        auto& b = (layer == ResistLayer::SoulMark)
            ? ws.resist_mid_pct[owner][slot] : ws.resist_top_pct[owner][slot];
        b[0] += crit;
        b[1] += fixed;
        b[2] += percent;
        if (slot == on_stage[owner]) {
            sync_damage_resist_view(owner);    
        }
    }

     
     
     
     
     
     
     
     
    int round_effect_start_round(int owner, int duration_rounds,
                                 EffectWindowKind window = EffectWindowKind::InRounds) const {
        if (window == EffectWindowKind::NextRounds) {
            return roundCount + 1;    
        }
         
        if (duration_rounds >= 2 && owner >= 0 && owner <= 1 && is_second_mover(owner)) {
            return roundCount + 1;
        }
        return roundCount;
    }

     
    bool is_second_mover(int owner) const {
        if (owner < 0 || owner > 1) {
            return false;
        }
        switch (ws.preemptive_right) {
            case PreemptiveRight::SEER_ROBOT_1: return owner == 1;
            case PreemptiveRight::SEER_ROBOT_2: return owner == 0;
            default: return false;   
        }
    }

     
     
     
     
     
     
     
     
    bool in_extra_action(int owner) const {
        if (owner < 0 || owner > 1) {
            return false;
        }
        if (currentState == State::BATTLE_FIRST_EXTRA_ACTION) {
            return !is_second_mover(owner);
        }
        if (currentState == State::BATTLE_SECOND_EXTRA_ACTION) {
            return is_second_mover(owner);
        }
        return false;
    }

     
     
     
    void declare_extra_action(int owner) {
        if (owner < 0 || owner > 1) {
            return;
        }
        ws.extra_action_pending[owner] = true;
    }

     
     
     
    bool consume_extra_action_declaration(int owner) {
        if (owner < 0 || owner > 1 || !ws.extra_action_pending[owner]) {
            return false;
        }
        ws.extra_action_pending[owner] = false;
        ++ws.extra_action_count[owner];
        return true;
    }

     
     
    void suppress_extra_action(int owner) {
        if (owner < 0 || owner > 1) {
            return;
        }
        cannot_act_round[owner] = true;
        ws.extra_action_pending[owner] = false;
    }

     
     
    void attach_hp_consume_mark(int marker_side, int marker_slot,
                                int target_side, int target_slot);
     
    void clear_hp_consume_marks(int side, int slot);
     
     
    void clear_hp_consume_marks_attached_by(int side, int slot);
     
     
    void settle_hp_consume_marks(int marker_side);

    void register_skill_effect(State trigger, int owner, std::unique_ptr<ContinuousEffect> effect) {
        if (owner < 0 || owner > 1) {
            return;
        }
        skills_effects.register_effect(trigger, owner, std::move(effect), round_effect_valid_id[owner]);
    }

    void register_soulmark_effect(State trigger, int owner, std::unique_ptr<ContinuousEffect> effect) {
        if (owner < 0 || owner > 1) {
            return;
        }
        soul_mark_effects.register_effect(trigger, owner, std::move(effect), round_effect_valid_id[owner]);
    }

    void register_suit_effect(State trigger, int owner, std::unique_ptr<ContinuousEffect> effect) {
        if (owner < 0 || owner > 1) {
            return;
        }
        suit_effects.register_effect(trigger, owner, std::move(effect), round_effect_valid_id[owner]);
    }

     
     
     
     
     
     
    void activate_suits();

     
     
    void resolve_equipment(int side);

     
     
     
     
     
     
    void invalidate_on_stage_effects(int owner) {
        ++round_effect_valid_id[owner];
        ++watcher_valid_id[owner];
        ++pipeline_valid_id[owner];    
         
        skills_effects.reset_round_count(owner);
        soul_mark_effects.reset_round_count(owner);
         
         
        attack_boost_grants[owner].clear();   
        force_execute_on_pp0[owner] = false;   
        ignore_pp[owner] = false;
        pp_reverse[owner] = false;
        pending_skill_replacement[owner] = SkillReplaceSource{};   
         
         
         
         
        rule_center_.clear_on_stage(owner, on_stage[owner]);
         
         
         
         
        event_center_.cleanup(roundCount, watcher_valid_id);
         
         
        pink_reduce_pct[owner] = 0;
        heal_mod_pct[owner] = 0;              
        anomaly_conversion[owner].clear();    
        elf_element_view_bound_slot[owner] = -1;   
    }

     
    void clearAllEffects() {
        skills_effects.clear();
        soul_mark_effects.clear();
        suit_effects.clear();    
        passive_effects.clear();    
        updater_effects.clear();
        rule_center_.clear_all();   
         
        attack_boost_grants[0].clear();
        attack_boost_grants[1].clear();
        force_execute_on_pp0[0] = false;
        force_execute_on_pp0[1] = false;
        ignore_pp[0] = false;
        ignore_pp[1] = false;
        pp_reverse[0] = false;
        pp_reverse[1] = false;
        pink_reduce_pct[0] = pink_reduce_pct[1] = 0;
        heal_mod_pct[0] = heal_mod_pct[1] = 0;
        anomaly_conversion[0].clear();
        anomaly_conversion[1].clear();
        block_offstage_to_onstage = false;    
        for (int side = 0; side < 2; ++side) {
            for (int slot = 0; slot < 6; ++slot) {
                pet_death_notified[side][slot] = false;
            }
        }
        death_interceptors.clear();           
        extra_spirits[0].clear();             
        extra_spirits[1].clear();
        hp_consume_marks.clear();             
        anomaly_view_layers.clear();          
        for (int side = 0; side < 2; ++side) {
            for (int slot = 0; slot < 6; ++slot) {
                last_damage_actor[side][slot] = -1;    
                last_landed_hit[side][slot] = {};      
            }
        }
        pending_skill_replacement[0] = SkillReplaceSource{};
        pending_skill_replacement[1] = SkillReplaceSource{};
        elf_element_view_bound_slot[0] = elf_element_view_bound_slot[1] = -1;
        for (int p = 0; p < 2; ++p) {
            for (ElfPet& pet : seerRobot[p].elfPets) {
                pet.soulmark_storage.clear();    
                pet.on_stage_storage.clear();    
            }
        }
        event_center_.clear_all();
        rule_center_.clear_all();
        damage_pipeline_.clear();
        install_default_damage_reduction();
        install_default_damage_block();
        install_default_damage_amp();
        install_default_damage_amp_extra();
        install_default_damage_guard_detect();
        install_default_damage_floor();
        pink_damage_pipeline_.clear();
        install_default_pink_mitigation();
         
        install_default_abnormal_mods();    
        trait_state_[0].clear();
        trait_state_[1].clear();
         
         
        clear_ability_levels(0);
        clear_ability_levels(1);
        hp_zero_converted[0] = hp_zero_converted[1] = false;
        skill_use_seq[0] = skill_use_seq[1] = 0;
        anomaly_duration_cap[0] = anomaly_duration_cap[1] = 0;    
        plugin_storage.clear();
        effect_arg_faults.clear();    
        effect_arg_faulted = false;
        effect_arg_reported_ = 0;
        effect_arg_faults_suppressed = 0;
        invalid_skill_damage_hooks.clear();
        sync_on_stage_trait(0);
        sync_on_stage_trait(1);
        install_common_trait_effects(this);
    }

     

     






    void cleanup_expired_effects();

     









    void invalidate_all_round_effects(int robotId) {
        if (robotId < 0 || robotId > 1) {
            return;
        }
         
         
         
         
         
         
        ws.revoke_round_slots(robotId);
        ++round_effect_valid_id[robotId];
        skills_effects.refresh_permanent_epoch(robotId, round_effect_valid_id[robotId]);
        soul_mark_effects.refresh_permanent_epoch(robotId, round_effect_valid_id[robotId]);
        suit_effects.refresh_permanent_epoch(robotId, round_effect_valid_id[robotId]);
         
         
        passive_effects.refresh_permanent_epoch(robotId, round_effect_valid_id[robotId]);
        skills_effects.reset_round_count(robotId);
        soul_mark_effects.reset_round_count(robotId);
         
        rule_center_.invalidate_stale(robotId, round_effect_valid_id[robotId]);
    }

     












    int register_break_callback(int owner, int duration_rounds,
                                std::function<void(BattleContext*)> fn);

     


    void remove_break_callback(int owner, int callback_id);

     

     






    int grant_immunity(int owner, ImmunityType type, uint64_t coverage,
                       uint64_t anomaly_mask = 0, int duration_rounds = 0, int source_id = 0,
                       bool soul_immunity = false,
                       EffectScope scope = EffectScope::ON_STAGE,
                       int counts = 0, int source_effect_id = -1,
                       ImmunityTier tier = ImmunityTier::Modern,
                       std::function<bool(const BattleContext*, int)> condition = nullptr,
                       ImmunityRoll roll = nullptr,
                       bool breakable = false) {
         
         
         
         
         
         
         
        const int caster = (breakable || type == ImmunityType::HEAL_BLOCK || type == ImmunityType::STAT_DROP_LOCK)
            ? 1 - owner : owner;
         
        const bool skill_window = currentState >= State::BATTLE_FIRST_ACTION_START
            && counts == 0 && !soul_immunity && scope == EffectScope::ON_STAGE;
        const int start = skill_window ? round_effect_start_round(caster, duration_rounds) : roundCount;
         
        const int source_valid_id = breakable ? round_effect_valid_id[caster] : 0;
        return rule_center_.grant_immune(owner, static_cast<int>(type), coverage, anomaly_mask,
                                         duration_rounds, start, source_id, soul_immunity,
                                         scope,  -1, counts, source_effect_id,
                                         static_cast<int>(tier), std::move(condition), std::move(roll),
                                         breakable, source_valid_id);
    }

    void revoke_immunity(int owner, int source_id) {
        rule_center_.revoke_immunity(owner, source_id);
    }

     
     









    int grant_chance_gate(int owner, int source_effect_id, ChanceTag tag, int threshold_pct,
                          int below_result, int above_result, uint32_t source_mask, int rounds,
                          EffectScope scope = EffectScope::ON_STAGE) {
        return rule_center_.grant_chance_gate(owner, source_effect_id, tag, threshold_pct,
                                              below_result, above_result, source_mask, rounds,
                                              roundCount, scope);
    }

     





    int rewrite_anomaly_chance(int protected_side, int actor, int pct, ChanceSource source,
                               ChanceTag tag = ChanceTag::AnomalyAttach) const {
        return rule_center_.rewrite_anomaly_chance(protected_side, actor, pct, tag, source,
                                                  roundCount);
    }

     



    bool is_immune(int owner, ImmunityType type, State timing, int status_id = 0) const {
        return rule_center_.is_immune(owner, static_cast<int>(type), state_coverage_bit(timing),
                                      roundCount, status_id,  -1,  -1,
                                      this);
    }

     
     
     
    bool is_immune_effect(int owner, ImmunityType type, State timing, int status_id = 0,
                          int tier_filter = -1) const {
        return rule_center_.is_immune(owner, static_cast<int>(type), state_coverage_bit(timing),
                                      roundCount, status_id,  0, tier_filter,
                                      this);
    }
    bool is_immune_soul(int owner, ImmunityType type, State timing, int status_id = 0,
                        int tier_filter = -1) const {
        return rule_center_.is_immune(owner, static_cast<int>(type), state_coverage_bit(timing),
                                      roundCount, status_id,  1, tier_filter,
                                      this);
    }

     
    bool resolve_immunity(int owner, ImmunityType type, State timing, int status_id = 0,
                          int soul_filter = -1, int tier_filter = -1) {
        return rule_center_.is_immune(owner, static_cast<int>(type), state_coverage_bit(timing),
                                      roundCount, status_id, soul_filter, tier_filter, this, this);
    }

     




    bool consume_immune(int owner, ImmunityType type, State timing, int status_id = 0,
                        int soul_filter = -1, int tier_filter = -1) {
        const bool consume_all = (type == ImmunityType::ANOMALY);
        return rule_center_.consume_immune(owner, static_cast<int>(type),
                                           state_coverage_bit(timing), roundCount,
                                           status_id, soul_filter, tier_filter, this, consume_all, this);
    }

     

     




    void register_damage_effect(DamagePhase phase, int owner, DamageEffectCategory category,
                                std::function<void(BattleContext*, int)> fn,
                                EffectScope scope = EffectScope::ON_STAGE,
                                BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        if (owner < 0 || owner > 1) return;
        damage_pipeline_.register_effect(phase, owner, category, std::move(fn),
                                         pipeline_valid_id[owner], scope == EffectScope::TEAM, copy);
    }

     

     







    void register_pink_damage_effect(PinkDamagePhase phase, int owner,
                                     std::function<void(BattleContext*, int)> fn,
                                     EffectScope scope = EffectScope::ON_STAGE,
                                     BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        if (owner < 0 || owner > 1) return;
        pink_damage_pipeline_.register_effect(phase, owner, std::move(fn),
                                              pipeline_valid_id[owner], scope == EffectScope::TEAM, copy);
    }

     
     
     
     

     



    void sync_on_stage_trait(int side) {
        if (side < 0 || side > 1) {
            return;
        }
        const ElfPet& pet = seerRobot[side].elfPets[on_stage[side]];
        trait_state_[side].own = effective_trait_from_common(pet.commonTrait);
    }

     




    bool is_trait_suppressed(int side, TraitKind kind) const {
        if (side < 0 || side > 1) {
            return false;
        }
        for (const TraitSuppression& s : trait_state_[side].suppressions) {
            if (s.kind != kind) {
                continue;
            }
            if (s.source_valid_id != 0 && s.source_valid_id != round_effect_valid_id[s.source_owner]) {
                continue;    
            }
            if (s.source_slot >= 0 && s.source_owner >= 0 && on_stage[s.source_owner] != s.source_slot) {
                continue;    
            }
            return true;
        }
        return false;
    }

     








    std::optional<EffectiveTrait> effective_common_trait(int side, TraitKind kind = TraitKind::None,
                                                         bool include_suppressed = false) const {
        if (side < 0 || side > 1) {
            return std::nullopt;
        }
        const EffectiveTrait& own = trait_state_[side].own;
        if (own.kind != TraitKind::None
            && (kind == TraitKind::None || own.kind == kind)
            && (include_suppressed || !is_trait_suppressed(side, own.kind))) {
            return own;
        }
        for (const TraitOverlay& e : trait_state_[side].copies) {
            if (kind != TraitKind::None && e.trait.kind != kind) {
                continue;
            }
            if (!include_suppressed && is_trait_suppressed(side, e.trait.kind)) {
                continue;
            }
            if (e.source_valid_id != 0 && e.source_valid_id != round_effect_valid_id[e.source_owner]) {
                continue;
            }
            if (e.source_slot >= 0 && e.source_owner >= 0 && on_stage[e.source_owner] != e.source_slot) {
                continue;
            }
            return e.trait;
        }
        return std::nullopt;
    }

     





    void suppress_common_trait(int target_side, TraitKind kind, int source_owner,
                               int source_valid_id = 0, int source_slot = -1) {
        if (target_side < 0 || target_side > 1) {
            return;
        }
        trait_state_[target_side].suppressions.push_back(
            TraitSuppression{kind, source_owner, source_slot, source_valid_id});
    }

     




    void copy_common_trait(int dest_side, const EffectiveTrait& trait,
                           int source_owner, int source_valid_id = 0, int source_slot = -1) {
        if (dest_side < 0 || dest_side > 1) {
            return;
        }
        TraitOverlay e;
        e.trait = trait;
        e.trait.copied = true;
        e.source_owner = source_owner;
        e.source_slot = source_slot;
        e.source_valid_id = source_valid_id;
        trait_state_[dest_side].copies.push_back(e);
    }

     
     
     
    template <typename Fn>
    void register_default_damage_effect(DamagePhase phase, int owner,
                                        DamageEffectCategory category, Fn&& fn,
                                        BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        register_damage_effect(phase, owner, category, std::forward<Fn>(fn),
                               EffectScope::TEAM, copy);
    }
    template <typename Fn>
    void register_default_pink_effect(PinkDamagePhase phase, int owner, Fn&& fn,
                                      BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        register_pink_damage_effect(phase, owner, std::forward<Fn>(fn), EffectScope::TEAM, copy);
    }

     












    void install_default_pink_mitigation();

     











    void install_default_damage_reduction();

     









    void install_default_damage_guard_detect();

     






    void install_default_damage_floor();

     









    void install_default_damage_amp_extra();

     












    void install_default_abnormal_mods();

     











    void install_default_damage_block();

     












    void install_default_damage_amp();

     


    bool has_round_effects(int robotId) const {
        if (robotId < 0 || robotId > 1) {
            return false;
        }
         
        return skills_effects.active_round_count(robotId) > 0
            || soul_mark_effects.active_round_count(robotId) > 0;
    }

     
    void log_operation(const std::string& op) {
#ifdef BATTLE_OP_LOGGING
        operation_log_ += op;
        operation_log_ += "|";
#endif
    }

    std::string get_operation_log() const { return operation_log_; }
    void clear_operation_log() { operation_log_.clear(); }

      void reset_operation_collection() { operation_collected = {false, false}; }
      bool has_collected_both_operations() const {
          return std::all_of(operation_collected.begin(), operation_collected.end(), [](bool v) { return v; });
      }

     
     
    void rewrite_round_choice(int side, int action_type, int index) {
        roundChoice[side][0] = action_type;
        roundChoice[side][1] = index;
    }

     
     
    bool reclass_offfield_gate_pass(int owner, int mark_id) const {
        const int src_slot = find_mark_in_roster(owner, mark_id);
        return !(block_offstage_to_onstage && src_slot != on_stage[owner]);
    }

     
    ElfPet& getPet(int robotId) { return seerRobot[robotId].elfPets[on_stage[robotId]]; }
    int opponent(int robotId) const { return 1 - robotId; }

     
     
     
     
    bool is_vanished(int side, int slot) const {
        if (side < 0 || side > 1 || slot < 0 || slot >= 6) {
            return false;
        }
        const ElfPet& pet = seerRobot[side].elfPets[slot];
        return pet.hp <= 0
            && pet.numericalBase[NumericalPropertyIndex::HP] <= 0;
    }

     
     
     
     
     
     
     
     
     
    int effective_size(int side) const {
        if (side < 0 || side > 1) {
            return 0;
        }
        int n = 0;
        for (int slot = 0; slot < 6; ++slot) {
            if (!is_vanished(side, slot)) {
                ++n;
            }
        }
        return n;
    }

     
     
    int effective_pos(int side, int slot) const {
        if (side < 0 || side > 1 || slot < 0 || slot >= 6 || is_vanished(side, slot)) {
            return -1;
        }
        int pos = 0;
        for (int s = 0; s < slot; ++s) {
            if (!is_vanished(side, s)) {
                ++pos;
            }
        }
        return pos;
    }

     
    int slot_at_effective_pos(int side, int pos) const {
        if (side < 0 || side > 1 || pos < 0) {
            return -1;
        }
        int cur = 0;
        for (int slot = 0; slot < 6; ++slot) {
            if (is_vanished(side, slot)) {
                continue;
            }
            if (cur == pos) {
                return slot;
            }
            ++cur;
        }
        return -1;
    }

     
     
    int effective_neighbor(int side, int slot, int k) const {
        const int pos = effective_pos(side, slot);
        if (pos < 0) {
            return -1;
        }
        const int target = pos + (k < 0 ? -(-k) : k);
        return slot_at_effective_pos(side, target);
    }

     
     
     
    bool is_effective_first(int side, int slot) const {
        return effective_pos(side, slot) == 0;
    }
    bool is_effective_last(int side, int slot) const {
        const int pos = effective_pos(side, slot);
        return pos >= 0 && pos == effective_size(side) - 1;
    }

     
     
    int count_extra_spirits(int side, ExtraSpiritState state) const {
        if (side < 0 || side > 1) {
            return 0;
        }
        int n = 0;
        for (const ExtraSpirit& es : extra_spirits[side]) {
            if (es.state == state) {
                ++n;
            }
        }
        return n;
    }

     
     
     
    int find_pet_with_soulmark(int owner, int soulmark_id) const {
        if (owner < 0 || owner > 1 || soulmark_id <= 0) {
            return -1;
        }
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& pet = seerRobot[owner].elfPets[slot];
            if (pet.hp > 0 && pet.soulMark.id == soulmark_id) {
                return slot;
            }
        }
        return -1;
    }

     
     
     
     
    int find_mark_in_roster(int owner, int soulmark_id) const {
        if (owner < 0 || owner > 1 || soulmark_id <= 0) {
            return -1;
        }
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& pet = seerRobot[owner].elfPets[slot];
            if (!is_vanished(owner, slot) && pet.soulMark.id == soulmark_id) {
                return slot;
            }
        }
        return -1;
    }

     
     
     
     
     
     
    bool off_field_stats_protected(int side, int slot) const {
        if (side < 0 || side > 1 || slot < 0 || slot >= 6) {
            return false;
        }
        if (slot == on_stage[side]) {
            return false;
        }
        if (rule_center_.has_off_field_protect(side)) {
            return true;
        }
         
         
         
         
         
         
        const ElfPet& pet = seerRobot[side].elfPets[slot];
         
        if (!is_boss_challenge && pet.hp > 0 && pet.hp < pet.numericalBase[NumericalPropertyIndex::HP]) {
            const int nano = find_mark_in_roster(side, 2431);
            if (nano >= 0 && seerRobot[side].elfPets[nano].hp > 0) return true;
        }
        if (find_mark_in_roster(side, 1581) >= 0) {
            const int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
            if (max_hp > 0 && pet.hp * 2 < max_hp) {
                return true;
            }
        }
        return false;
    }

     
     
     
     
     
    int host_side = 0;
    int challenger_side() const { return 1 - host_side; }
     
     
    int deferred_switch_slot[2]{-1, -1};

     
     
     
    int forced_expel_pending[2]{0, 0};

     
     
     
     
     
     
     
     
     
     
     
     
    void set_defeat_effects_suppressed(int side, bool on) {
        if (side >= 0 && side <= 1) {
            event_center_.defeat_effects_suppressed[side] = on;
        }
    }
    bool is_defeat_effects_suppressed(int side) const {
        return side >= 0 && side <= 1 && event_center_.defeat_effects_suppressed[side];
    }

     
    void set_current_player(int player_id) { current_player_id_ = player_id; }

     
    std::string getStateJson() const;
    std::string getFullStateJson() const;

     
     
    std::optional<BinaryChanceReplay> binary_chance_replay;

private:
    friend class BattleClone;
     
    BattleContext(IControlBlock*, const SeerRobot[], SbsRng);
};

#endif
