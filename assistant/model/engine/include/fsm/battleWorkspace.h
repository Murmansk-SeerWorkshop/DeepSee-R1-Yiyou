#ifndef BATTLE_WORKSPACE_H
#define BATTLE_WORKSPACE_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <effects/effect.h>
#include <effects/pink_damage_pipeline.h>
#include <entities/numerical-properties.h>

 
class BattleContext;

enum class PreemptiveRight {
    SEER_ROBOT_1,
    SEER_ROBOT_2,
    NONE
};

struct DamageSnapshot {
    int attackerId = -1;
    int defenderId = -1;
    int base = 0;
    int afterAdd = 0;
    int afterMul = 0;
    int final = 0;
    int addPct = 0;
    double mulCoef = 1.0;
    bool isRed = true;
    bool isDirect = false;
    bool isFixed = false;
    bool isTrueDamage = false;
    bool isWhiteNumber = false;
    bool isCrit = false;
     
     
     
    int hitCount = 1;
     
     
     
     
     
     
     
     
    bool skip_routine_block = false;
     
     
    int attribute_element[2] = {0, 0};

     
     
     
     
    void begin_reduction();
    void reduce_general(int pct);
    void reduce_extra(int pct);
    void reduce_extra_fraction(int paid, int total);

private:
    void rebase_reduction();
    void apply_reduction();
    int reduce_from_ = 0;       
    int reduced_ = 0;           
    int64_t general_pct_ = 0;
    int64_t extra_num_ = 1;
    int64_t extra_den_ = 1;
};

 
inline void DamageSnapshot::begin_reduction() {
    reduce_from_ = reduced_ = final;
    general_pct_ = 0;
    extra_num_ = extra_den_ = 1;
}

inline void DamageSnapshot::rebase_reduction() {
    if (final != reduced_) {
        begin_reduction();
    }
}

inline void DamageSnapshot::reduce_general(int pct) {
    rebase_reduction();
    general_pct_ += pct;
    apply_reduction();
}

inline void DamageSnapshot::reduce_extra(int pct) {
    reduce_extra_fraction(std::clamp(pct, -100, 100), 100);
}

 
inline void DamageSnapshot::reduce_extra_fraction(int paid, int total) {
    if (total <= 0 || paid < -total || paid > total)
        throw std::invalid_argument("额外减伤分数超出范围");
    rebase_reduction();
    int64_t num = static_cast<int64_t>(total) - paid, den = total;
    const auto common = std::gcd(num, den);
    num /= common;
    den /= common;
    const auto cross_num = std::gcd(num, extra_den_);
    const auto cross_den = std::gcd(den, extra_num_);
    if (__builtin_mul_overflow(extra_num_ / cross_den, num / cross_num, &extra_num_)
        || __builtin_mul_overflow(extra_den_ / cross_num, den / cross_den, &extra_den_)) {
        throw std::overflow_error("额外减伤连乘超出范围");
    }
    apply_reduction();
}

inline void DamageSnapshot::apply_reduction() {
    const __int128 num =
        static_cast<__int128>(100 - std::clamp<int64_t>(general_pct_, -100, 100)) * extra_num_;
    const __int128 den = static_cast<__int128>(100) * extra_den_;
    const __int128 value =
        (reduce_from_ * num + (num < den ? den - 1 : 0)) / den;
    if (value > std::numeric_limits<int>::max()) {
        throw std::overflow_error("百分比减伤后超出 int 范围");
    }
    reduced_ = final = reduce_from_ <= 0 || num == 0 ? 0 : static_cast<int>(value);
}

 






















struct SkillView {
    int value = -1;
    bool rewritten = false;
    double fraction = 0.0;    

     
    SkillView& operator=(int v) { value = v; fraction = 0.0; rewritten = true; return *this; }
    SkillView& operator+=(int v) { value += v; rewritten = true; return *this; }
     
    operator int() const { return value; }

     
    void materialize(int v, double rest = 0.0) { value = v; fraction = rest; }
     
    void consume() { rewritten = false; }
};

inline std::ostream& operator<<(std::ostream& os, const SkillView& v) {
    return os << v.value;
}

 

















struct SkillReplaceSource {
    bool active = false;
    int source_owner = 0;   
    int slot = -1;          
    int party_slot = -1;    
};

 





struct BattleWorkspace {
     
     
     
     
     
     
     
     
     
     
    BattleWorkspace() { reset(); }
    void reset() {
        *this = BattleWorkspace(AllDefaultTag{});
         
        for (int i = 0; i < 2; i++) {
            hit_rate_mod[i] = 1.0f;
            hit_rate_mod_attack[i] = 1.0f;
            crit_rate_mod[i] = 1.0f;
            must_crit[i] = false;
            attribute_must_miss[i] = false;
            cached_crit_damage[i] = 200;   
            skill_exec_result[i] = SkillExecResult::SKILL_INVALID;
            skill_resolution_flags[i] = SkillResolutionFlags{false, false};
            skill_pp_cost_multiplier[i] = 1;
            restraint_view[i] = -1.0;   
             
            skill_power_view[i].value = -1;
            skill_power_view[i].rewritten = false;
             
            combo_view[i].value = 1;
            combo_view[i].rewritten = false;
            combo_count_resolver[i] = nullptr;    
            combo_hit_hook[i] = nullptr;
            skill_effect_source[i] = SkillReplaceSource{};   
        }
    }

private:
    struct AllDefaultTag {};
     
    explicit BattleWorkspace(AllDefaultTag) {}

public:
     
    int roundChoice[2][2]{};      
    int lastActionType[2]{};      
    int lastActionIndex[2]{};     

     
    PreemptiveRight preemptive_right = PreemptiveRight::NONE;
    int preemptive_level[2]{};    
    int guaranteed_first[2]{};    
                                  

     
    DamageSnapshot pendingDamage;    
    DamageSnapshot resolvedDamage;   

     
     
     
     
    PinkDamageResolved resolvedPink;

     
     
     
     
     
     
     
     
     
     
    int  action_start_abnormal_damage_ids[2][8]{};
    int  action_start_abnormal_damage_amounts[2][8]{};
    int  action_start_abnormal_damage_count[2]{};
    bool action_start_abnormal_damage_pending[2]{};

     
     
     
     
     
     
     
     
    bool anomaly_applied_by_opponent[2]{};

     
     
     
    int damage_reduce_flat[2][4]{};    
    int damage_reduce_add[2][4]{};     
     
     
     
     
    int first_to_exhaust_foe = -1;
    int damage_reduce_mul[2][4]{};     

     
    float dodge_rate[2]{};          
     
     
     
     
     
    int speed_ignore_points[2]{};
     
     
     
     
    int defense_ignore_pct[2]{};
     
     
     
     
     
     
    bool boost_pierced[2]{};
    float hit_rate_mod[2] = {1.0f, 1.0f};    
     
     
     
     
     
    float hit_rate_mod_attack[2] = {1.0f, 1.0f};
    float crit_rate_mod[2] = {1.0f, 1.0f};   
     
     
     
     
    float crit_rate_add[2]{};
     
     
     
     
     
     
     
     
     
     
    int instant_kill_permille_bonus[2]{};
     
     
     
     
    bool must_crit[2]{};
     
     
     
     
    bool attribute_must_miss[2]{};
     
     
     
     
     
     
    bool must_hit_grant[2]{};
     
     
     
     
     
    bool accuracy_fix_grant[2]{};
     
     
     
    float damage_add_pct[2]{};         
    int   damage_add_flat[2]{};        
    int   damage_add_extra_mul[2][4]{};  
     
     
    static constexpr std::size_t kRoundSlotCount = 48;
    std::array<double, kRoundSlotCount> round_granted[2]{};

    template <typename Visit>
    void visit_round_slots(Visit visit) {
        std::size_t n = 0;
        for (int side = 0; side < 2; ++side) {
            visit(n++, round_pp_multiplier[side]);
            visit(n++, damage_add_pct[side]);
            visit(n++, damage_add_flat[side]);
            visit(n++, dodge_rate[side]);
            visit(n++, hit_rate_mod[side]);
            visit(n++, crit_rate_add[side]);
            visit(n++, must_crit[side]);
            visit(n++, attribute_must_miss[side]);
            for (int i = 0; i < 4; ++i) {
                visit(n++, damage_add_extra_mul[side][i]);
                visit(n++, damage_reduce_flat[side][i]);
                visit(n++, damage_reduce_add[side][i]);
                visit(n++, damage_reduce_mul[side][i]);
            }
        }
    }
     
    void count_round_slots(int owner, int sign) {
        visit_round_slots([&](std::size_t n, const auto& slot) {
            round_granted[owner][n] += sign * static_cast<double>(slot);
        });
    }
    void revoke_round_slots(int owner) {
        visit_round_slots([&](std::size_t n, auto& slot) {
            const double granted = std::exchange(round_granted[owner][n], 0.0);
            if (granted == 0.0) return;
            using Slot = std::remove_reference_t<decltype(slot)>;
            if constexpr (std::is_same_v<Slot, bool>) slot = false;
            else slot = static_cast<Slot>(slot - granted);
        });
    }
     
     
     
    int   damage_floor[2]{};
     
     
    numerical_properties battle_attrs[2];         
    int  view_levels[2][6]{};          
     
     
     
     
     
    int  hit_levels[2][6]{};
    int  hit_levels_after[2][6]{};
    bool hit_levels_set = false;
     
    struct HitPurge {
        bool targeted[2]{};
        bool removed[2][6]{};
    } hit_purge;
                                     
                                     
                                     
     
     
     
     
     
    int hit_level_extra[2]{};
    int view_elementalAttributes[2][2]{};

     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    int eff_crit_resist_pct[2]{};      
    int eff_fixed_resist_pct[2]{};     
    int eff_percent_resist_pct[2]{};   
    int base_resist_pct[2][3]{};       
    int resist_mid_pct[2][6][3]{};     
    int resist_top_pct[2][6][3]{};     
     
     
     
    bool ignore_top_resist[2]{};

     
    bool has_attacked[2]{};            
    bool skill_used[2]{};              

     
     
     
    bool before_hit_anchor_fired{};

     
     
     
     
     
     
     
     
     
     
     
     
     
     
    bool extra_action_pending[2]{};  
    int extra_action_count[2]{};       

    SkillExecResult skill_exec_result[2] = {SkillExecResult::SKILL_INVALID,
                                            SkillExecResult::SKILL_INVALID};
    SkillResolutionFlags skill_resolution_flags[2] = {{false, false}, {false, false}};
    bool skill_resolution_ready[2]{};
    int skill_pp_cost_multiplier[2] = {{1}, {1}};
     
    int round_pp_multiplier[2]{1,1};
     
    struct SkillHealConversion {
        int denominator = 0;
        int source_epoch = 0, target_epoch = 0;
    } skill_heal_conversion[2]{};
    bool skill_pp_cost_consumed[2]{};

     
     
     
    struct AttackCredential {
        bool valid = false;                   
        bool ignore_attack_immunity = false;  
        bool ignore_damage_limit = false;     
        bool force_execute = false;           
         
         
         
         
         
         
        bool must_hit = false;
         
         
        bool accuracy_fix_100 = false;
        int  level = 0;                       
    };
    AttackCredential attack_credential[2];    

     
     
    bool ignore_shield[2]{};    

     
     
     
     
    int shield_absorb_bonus_pct[2]{};
     
    int shield_damage_absorbed[2][6]{};
     
     
     
    bool priority_nullified[2]{};
     
     
    bool nutao_took_attack_damage[2]{};
     
     
    bool diwang_pending_reduce[2]{};
    bool diwang_phase_drain_arm[2]{};
     
     
    int optimal_elem_rounds[2]{};
     
     
     
     
     
     
    bool nonnative_immune_armed[2]{};
     
     
    bool gla_parity_flag[2]{};

     
     
    int last_heal_amount[2]{};

     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    int raw_attack_damage[2]{};
     
     
     
    int red_damage_roll_min[2] = {-1, -1};
    int red_damage_roll_max[2] = {-1, -1};

     
     
     
     
     
     
     
     
    SkillView skill_power_view[2];

     
     
     
     
     
     
     
    SkillView combo_view[2];

     
     
     
     
     
    int skill_use_seq_round_start[2]{};

     
     
     
     
     
     
     
     
     
     
     
    std::function<int(BattleContext*)> combo_count_resolver[2];
    std::function<void(BattleContext*, int)> combo_hit_hook[2];

     
     
     
    SkillReplaceSource skill_effect_source[2];

     
     
     
     
    int skill_element_view[2][2]{};

     
     
     
     
     
     
     
     
     
    int skill_type_view[2]{};
     
    bool sum_attack_values[2]{};

     
     
     
    double restraint_view[2] = {-1.0, -1.0};
     
     
    bool no_weakness[2]{};

     
     
     
     
     
    int  skill_element_grant[2][2]{};
    bool skill_element_grant_valid[2]{};

     
     
     
     
     
     
     
     
     
    int  guard_detect_damage[2]{};
    bool guard_detect_happened[2]{};

     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    int  round_taken_attack_damage[2]{};

     
     
     
     
    bool force_involve[2]{};

     
     
     
     
     
     
     
     
    int  hit_invalid_mode[2]{};         
    bool hit_invalid_detected[2]{};     
    bool hit_invalid_zero_damage[2]{};

     
     
    int flat_after_level[2][5]{};
    int cached_speed[2]{};             
    int cached_crit_damage[2] = {200, 200};       

     
     
     
     
     
     
    int getTempAbilityValue(int owner, NumericalPropertyIndex i,
                            bool pierce_boost = false) const {
        return static_cast<int>(getTempAbilityExact(owner, i, pierce_boost));
    }
     
     
    double getTempAbilityExact(int owner, NumericalPropertyIndex i,
                               bool pierce_boost = false) const {
        if (owner < 0 || owner >= 2) {
            throw std::out_of_range("Owner index out of range");
        }
        auto &level = view_levels[owner];
        int index = static_cast<int>(i);
        if (index < 0 || index >= 6) {
            throw std::out_of_range("Index out of range");
        }
         
         
         
         
        const int raw_level = level[index];
        const int level_eff =
            (pierce_boost && raw_level > 0) ? 0
            : (raw_level < -6 ? -6 : (raw_level > 6 ? 6 : raw_level));
         
         
         
         
         
        if (i == NumericalPropertyIndex::HP) {
            return battle_attrs[owner][NumericalPropertyIndex::HP];
        }
        const int flat = flat_after_level[owner][index];
        const double base = static_cast<double>(battle_attrs[owner][i]) - flat;
        if (level_eff >= 0) {
            return base * ((level_eff + 2) / 2.0) + flat;
        }
         
         
         
         
         
         
        return base * (2.0 / (2 - level_eff)) + flat;
    }
};

#endif  
