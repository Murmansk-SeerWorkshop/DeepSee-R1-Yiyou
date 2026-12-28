#ifndef CORE_API_H
#define CORE_API_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>

#include <fsm/binary_chance.h>
#include <primitives/battle_primitives.h>
#include <plugin/plugin_interface.h>

 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr uint32_t kPluginAbiVersion = 17;  
class Skills;

 
struct CoreApi {
     
     
    uint32_t abi_version = kPluginAbiVersion;
    size_t api_size = sizeof(CoreApi);

     
    const char* version = nullptr;

     
    ApplyAnomalyResult (*apply_anomaly)(BattleContext*, int target, int anomaly_id,
                                        int duration_rounds, int actor) = nullptr;
     
     
     
     
     
     
    ApplyAnomalyResult (*apply_anomaly_checked)(BattleContext*, int target, int anomaly_id,
                                                int duration_rounds, int actor,
                                                int chance_pct,
                                                ChanceSource source) = nullptr;
    ApplyAnomalyResult (*apply_anomaly_ancient_checked)(BattleContext*, int target,
                                                        int anomaly_id, int duration_rounds,
                                                        int actor, int chance_pct,
                                                        ChanceSource source) = nullptr;
    ApplyAnomalyResult (*apply_anomaly_raw_checked)(BattleContext*, int target, int anomaly_id,
                                                    int duration_rounds, int actor,
                                                    int chance_pct,
                                                    ChanceSource source) = nullptr;
     
    BreakResult (*break_round_effects)(BattleContext*, int target) = nullptr;
     
     
    int (*clear_stat_boosts)(BattleContext*, int target) = nullptr;
     
     
    int (*transfer_stat_boosts)(BattleContext*, int from, int to) = nullptr;
     
    HealResult (*heal_amount)(BattleContext*, int target, int amount) = nullptr;
     
    void (*grant_guaranteed_first)(BattleContext*, int owner, int tier) = nullptr;
     
     
    StatChangeResult (*stat_change)(BattleContext*, int target, int stat, int delta) = nullptr;
     
     
     
    StatDropResult (*stat_drop)(BattleContext*, int target, int stat, int amount,
                                int actor) = nullptr;
     
     
     
     
    int (*seal_skill)(BattleContext*, int source, int target, int effect_id, bool attribute,
                      bool attack, int count, int duration_rounds, bool penetrable,
                      int source_slot, EffectScope scope, bool hit_invalid, int chance_pct,
                      bool consumed_when_pierced) = nullptr;
     
     
     
    void (*hit_effect_invalid)(BattleContext*, int target, HitInvalidMode mode, int count,
                               bool is_attribute_skill, int source_id) = nullptr;
     
     
    int (*reset_hp)(BattleContext*, int target, int pct) = nullptr;
     
    StatReversalResult (*stat_reversal)(BattleContext*, int target) = nullptr;
     
     
    StatReversalResult (*stat_boost_reversal)(BattleContext*, int target) = nullptr;
     
    FixedDamageResult (*fixed_damage)(BattleContext*, int target, int amount) = nullptr;
     
     
    EffectWindowKind (*effect_window_kind)(int effect_id) = nullptr;
     
     
     
     
     
    double (*restraint_multiplier)(const int attacker_elem[2], const int defender_elem[2]) = nullptr;
     
     
    FixedDamageResult (*deal_pink_damage)(BattleContext*, int target, int amount,
                                          DamageKind kind, int actor) = nullptr;
     
     
     
     
     
     
     
     
    PpReduceResult (*pp_reduce)(BattleContext*, int target, int amount) = nullptr;
     
     
     
     
    PpReduceResult (*pp_zero_slot)(BattleContext*, int target, int slot, int actor) = nullptr;
     
     
     
     
    int (*pp_restore)(BattleContext*, int target, int amount, bool only_empty) = nullptr;
     
     
     
    int (*pp_restore_slot)(BattleContext*, int side, int pet_slot, int skill_slot) = nullptr;
    int (*pp_restore_points)(BattleContext*, int target, int slot, int points) = nullptr;
     
     
     
    int (*clear_stat_drops)(BattleContext*, int target) = nullptr;
     
     
     
    FixedDamageResult (*deal_true_damage)(BattleContext*, int target, int amount, int actor) = nullptr;
     
     
     
     
    HpZeroResult (*force_hp_to_zero)(BattleContext*, int target, int actor) = nullptr;
     
     
     
    ApplyAnomalyResult (*apply_anomaly_ancient)(BattleContext*, int target, int anomaly_id,
                                                int duration_rounds, int actor) = nullptr;
     
     
    ApplyAnomalyResult (*apply_anomaly_raw)(BattleContext*, int target, int anomaly_id,
                                            int duration_rounds, int actor) = nullptr;
     
     
     
    DrainHpResult (*drain_hp)(BattleContext*, int actor, int target, int fraction_denom) = nullptr;
     
     
     
    int (*count_dead)(const BattleContext*, int side, DeadScope scope) = nullptr;
     
     
    int (*reduce_max_hp_pct)(BattleContext*, int side, int slot, int pct, int floor) = nullptr;
    int (*raise_max_hp_pct)(BattleContext*, int side, int slot, int pct) = nullptr;
     
    DefeatResult (*defeat_pet)(BattleContext*, int side, int slot, int actor, DefeatCause cause) = nullptr;
    int (*revive_pet)(BattleContext*, int side, int slot, int hp) = nullptr;
     
     
    VanishResult (*vanish_spirit)(BattleContext*, int side, int slot, int actor) = nullptr;
    int (*vanish_dead_spirits)(BattleContext*, int side, int count, bool include_extra) = nullptr;
     
     
    void (*register_death_interceptor)(BattleContext*, DeathInterceptor interceptor) = nullptr;
    void (*remove_death_interceptors)(BattleContext*, int source_effect_id) = nullptr;
     
     
     
    void (*attach_hp_consume_mark)(BattleContext*, int marker_side, int marker_slot,
                                   int target_side, int target_slot) = nullptr;
     
    void (*suppress_extra_action)(BattleContext*, int owner) = nullptr;
     
     
     
    int (*reduce_max_hp_flat)(BattleContext*, int side, int slot, int amount, int floor) = nullptr;
    int (*raise_max_hp_flat)(BattleContext*, int side, int slot, int amount) = nullptr;
     
     
     
     
     
     
     
    FixedDamageResult (*deal_attribute_damage)(BattleContext*, int target, int points,
                                               const int element[2], int actor) = nullptr;
     
     
     
     
    RandomAnomalyResult (*attach_random_anomalies)(BattleContext*, int target,
                                                   const std::vector<int>& base_pool,
                                                   int count, int probability_pct, int actor,
                                                   ChanceSource source) = nullptr;
     
     
    int (*reduce_active_anomaly_rounds)(BattleContext*, int target, int delta) = nullptr;
     
     
     
     
    bool (*has_active_anomaly)(BattleContext*, int target, int status_id) = nullptr;
     
     
    int (*get_abnormal_status_end_round)(const BattleContext*, int target, int status_id) = nullptr;
     
     
    void (*set_abnormal_status_end_round)(BattleContext*, int target, int status_id,
                                          int end_round) = nullptr;
     
     
    int (*dispel_active_anomalies)(BattleContext*, int target) = nullptr;
     
     
     
    int (*cure_anomalies)(BattleContext*, int target, const int* anomaly_ids, int count) = nullptr;
     
     
     
     
    OffFieldTrueDamageResult (*deal_off_field_true_damage)(BattleContext*, int side, int slot,
                                                           int amount, int actor,
                                                           int residue_floor) = nullptr;
     
     
     
     
    void (*retrigger_entrance)(BattleContext*, int side, int slot) = nullptr;
     
     
    int (*set_anomaly_rounds)(BattleContext*, int target, int status_id, int rounds) = nullptr;
     
     
     
     
    int (*consume_shield)(BattleContext*, int target, int amount, int* broken_count) = nullptr;
     
     
    int (*clear_stat_boosts_as)(BattleContext*, int target, int actor) = nullptr;
    int (*transfer_stat_boosts_as)(BattleContext*, int from, int to, int actor) = nullptr;
     
     
     
    bool (*is_spirit_king)(const BattleContext*, int side, int slot) = nullptr;
     
     
     
     
     
    void (*set_anomaly_view_layers)(BattleContext*, int effect_id, int side, int layers) = nullptr;
    int (*get_anomaly_view_layers)(const BattleContext*, int effect_id, int side) = nullptr;
     
     
    bool (*roll_native_percent)(BattleContext*, ChanceSiteKind source, int rule_id, int subsite_id,
                                int actor, int target, int percent) = nullptr;
    bool (*roll_legacy_gate)(BattleContext*, int pass, int total, ChancePoint, ChanceSingleton) = nullptr;
    int (*choose_legacy_range)(BattleContext*, int low, int high, ChancePoint, ChanceSingleton) = nullptr;
    int (*choose_legacy_slot)(BattleContext*, std::span<const ChanceOption>, ChancePoint, ChanceSingleton) = nullptr;
    int (*choose_legacy_rejection_slot)(BattleContext*, std::span<const ChanceOption>, ChancePoint) = nullptr;
    HpZeroResult (*force_hp_to_zero_at)(BattleContext*, int target, int slot, int actor) = nullptr;
    int (*sample_legacy_range)(BattleContext*, int low, int high, ChanceSingleton) = nullptr;
    DrainHpResult (*drain_hp_amount)(BattleContext*, int actor, int target, int amount) = nullptr;
     
    int (*extra_attack_damage)(BattleContext*, int side, const Skills&, int power, int boost_pct) = nullptr;
     
    bool (*same_element)(const int actor[2],const int skill[2]) = nullptr;
    bool (*native_element)(const int actor[2],const int skill[2]) = nullptr;
};

 
 
const CoreApi& core_api();

 
struct PluginInitApi {
    IEffectRegistry* registry;
    const CoreApi* core;
};

 
 
 
 
inline void verify_plugin_abi(const CoreApi* core) {
    if (!core) {
        return;
    }
    if (core->abi_version != kPluginAbiVersion || core->api_size != sizeof(CoreApi)) {
        std::fprintf(stderr,
                     "[plugin-abi] FATAL: 插件与内核 ABI 不匹配——core abi=%u size=%zu，"
                     "本 dylib 期望 abi=%u size=%zu。\n"
                     "[plugin-abi] 修复：全量重建（cmake --build build --clean-first "
                     "或 python3 tools/run_regression.py --clean-first）。\n",
                     core->abi_version, core->api_size,
                     kPluginAbiVersion, sizeof(CoreApi));
        std::abort();
    }
}

#endif  