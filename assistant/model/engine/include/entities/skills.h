#include <utils/sbs_rand.h>
#ifndef SKILLS_H
#define SKILLS_H

#include <algorithm>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>
#include <db/official_data_repository.h>
#include <effects/effect.h>
#include <effects/effect_unit.h>
#include <entities/effect_param.h>
#include <plugin/plugin_interface.h>

 
class BattleContext;
enum class State;
enum class SkillType {
    Physical = 0,
    Special = 1,
    Attribute = 2,
};

 
enum class SkillUsabilityEffectType {
    IgnorePP,
    ForceRespectPP,
};

struct SkillUsabilityEffectEntry {
    int effectId = -1;
    SkillUsabilityEffectType type = SkillUsabilityEffectType::IgnorePP;
    bool active = true;
};

 
enum class SkillSelectionResult {
    SELECTABLE,    
    PP_EMPTY,      
    LOCKED,        
};

 
enum class SkillUsageResult {
    OK,       
    MISS,     
    SEALED,   
    HIT_INVALID,   
};

 
 
 
 
 
 
 
 
 
 
struct SkillEffectNode {
    Effect effect;
    State registerState;

    SkillEffectNode(Effect effect_, State registerState_)
        : effect(effect_)
        , registerState(registerState_) {}
};

class Skills {
public:
    Skills() = delete;
     
     
    struct EmptyPetTag {};
    explicit Skills(EmptyPetTag) : id(-1) {
        name = "空位";
        maxPP = 0;
        pp = 0;
    }
    Skills(int id) : id(id) {
        if (!loadSkills()) {
            throw std::runtime_error("Failed to load skill with id: " + std::to_string(id));
        }
    }
     
     
    Skills(int id, const official_data::MonsterRecord& monster,
           std::vector<EffectParamOverride> arg_overrides = {},
           const DisabledEffects& disabled = {});
     
    Skills(const Skills& other)
        : is_locked(other.is_locked)
        , maxPP(other.maxPP)
        , pp(other.pp)
        , id(other.id)
        , name(other.name)
        , type(other.type)
        , power(other.power)
        , accuracy(other.accuracy)
        , must_hit(other.must_hit)
        , critical_strike_rate(other.critical_strike_rate)
        , combo_min(other.combo_min)
        , combo_max(other.combo_max)
        , penetration_flags(other.penetration_flags)
        , priority(other.priority)
        , element{other.element[0], other.element[1]}
        , rawEffectRecords(other.rawEffectRecords)
        , effectBranches(other.effectBranches)
        , selection_effects_(other.selection_effects_)
        , usabilityEffects(other.usabilityEffects)
        , carryEffects(other.carryEffects)
        , parsed_program_(other.parsed_program_) {}
     
    Skills& operator=(const Skills& other) {
        if (this == &other) {
            return *this;
        }
        is_locked = other.is_locked;
        maxPP = other.maxPP;
        pp = other.pp;
        id = other.id;
        name = other.name;
        type = other.type;
        power = other.power;
        accuracy = other.accuracy;
        must_hit = other.must_hit;
        critical_strike_rate = other.critical_strike_rate;
        combo_min = other.combo_min;
        combo_max = other.combo_max;
        penetration_flags = other.penetration_flags;
        priority = other.priority;
        element[0] = other.element[0];
        element[1] = other.element[1];
        rawEffectRecords = other.rawEffectRecords;
        effectBranches = other.effectBranches;
        selection_effects_ = other.selection_effects_;
        usabilityEffects = other.usabilityEffects;
        carryEffects = other.carryEffects;
        parsed_program_ = other.parsed_program_;
        return *this;
    }
    ~Skills() = default;
     
     
     
     
    bool loadSkills();
    bool skill_usable(const BattleContext* ctx = nullptr, int owner = -1) const;
     
     
     
     
     
    void register_usability_effect(int effectId, SkillUsabilityEffectType type, bool active = true) {
        for (auto& entry : usabilityEffects) {
            if (entry.effectId == effectId) {
                entry.type = type;
                entry.active = active;
                return;
            }
        }
        usabilityEffects.push_back(SkillUsabilityEffectEntry{effectId, type, active});
    }
    void set_usability_effect_active(int effectId, bool active) {
        for (auto& entry : usabilityEffects) {
            if (entry.effectId == effectId) {
                entry.active = active;
                return;
            }
        }
    }
    void remove_usability_effect(int effectId) {
        for (auto it = usabilityEffects.begin(); it != usabilityEffects.end(); ++it) {
            if (it->effectId == effectId) {
                usabilityEffects.erase(it);
                return;
            }
        }
    }
    void clear_usability_effects() { usabilityEffects.clear(); }
    static bool is_base_priority_effect(const Effect& effect) noexcept;
    static bool is_parsed_unit_effect(const Effect& effect) noexcept;
    Effect clone_effect(int effectId, EffectArgs args = {}) const;
    void add_effect_node(SkillExecResult result, SkillEffectNode node);
     
    std::span<const EffectUnit> parsed_units() const noexcept {
        return parsed_program_ ? parsed_program_->units() : std::span<const EffectUnit>{};
    }

     
     
    SkillSelectionResult query_selectable(const BattleContext* ctx, int owner) const;
    void on_selected(BattleContext* ctx, int owner);
     
    SkillUsageResult query_usage(BattleContext* ctx, int owner);
     
     
    std::pair<SkillExecResult, SkillResolutionFlags> execute(BattleContext* ctx, int owner, State trigger_state);

private:
     
     
    void apply_arg_overrides();

     
     
    void register_branch(BattleContext* ctx, int owner, SkillExecResult result,
                         const SkillResolutionFlags& flags, SkillUsageResult usage);

public:
    bool is_locked = false;
     
     
    int maxPP = 0;
    int pp = 0;   
    int id = -1;
    std::string name;

     
    SkillType type = SkillType::Physical;
    int power = 0;
    int accuracy = 0;
    bool must_hit = false;    
    float critical_strike_rate = 0.0f;

     
     
     
     
     
     
     
     
     
     
     
    int combo_min = 1;
    int combo_max = 1;

     
     
     
    int roll_combo_count(BattleContext& ctx, int owner) const;
     
     
     
    struct PenetrationFlags {
        bool ignore_attack_immunity = false;   
        bool ignore_damage_limit = false;      
        bool force_execute = false;            
        int  level = 0;                        
    };
    PenetrationFlags penetration_flags;
    int priority = 0;    
    int element[2] = {0, 0};   
    std::vector<official_data::SkillEffectRecord> rawEffectRecords;
     
     
    std::vector<EffectParamOverride> arg_overrides_;
     
     
    DisabledEffects disabled_;

     
     
     
     
     
     
     
     
     
     
     
    std::map<SkillExecResult, std::vector<SkillEffectNode>> effectBranches;

     
     
    std::vector<SkillEffectNode> selection_effects_;

     
     
    std::vector<SkillUsabilityEffectEntry> usabilityEffects;

     
     
     
     
     
     
    std::vector<std::pair<int, CarryEffectFn>> carryEffects;

private:
     
    std::shared_ptr<const ParsedEffectProgram> parsed_program_;
};

#endif  

 
 
 
 
 
 
const std::vector<int>& kernel_penetration_effect_ids();
