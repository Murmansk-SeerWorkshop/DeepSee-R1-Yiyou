#ifndef RULE_CENTER_H
#define RULE_CENTER_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>

#include <effects/continuousEffect.h>   

class BattleContext;

 
enum class ImmunityType {
    BREAK,        
    DAMAGE,       
     
     
     
     
     
    PINK_DAMAGE,
    STAT_DROP,    
    ANOMALY,      
    HEAL_BLOCK,   
     
     
     
     
     
     
    STAT_CLEAR,
     
     
     
     
     
     
    INSTANT_KILL,
     
     
     
     
     
     
     
     
     
     
     
     
    STAT_BOOST,
     
     
     
     
     
     
    STAT_DROP_LOCK,
    FIXED_DAMAGE, PERCENT_DAMAGE,  
    LETHAL_DAMAGE,  
    SKILL_HEAL_BLOCK,  
};

 
 
 
 
 
 
 
enum class ChanceTag {
    AnomalyAttach = 0,    
};

 
 
 
 
 
enum class ChanceSource {
    Skill = 0,      
    SoulMark = 1,   
    Trait = 2,      
    Suit = 3,       
};

 
inline uint32_t chance_source_bit(ChanceSource s) {
    return 1u << static_cast<int>(s);
}
 
constexpr uint32_t kChanceSourceAll = 0xFu;

 
enum class RuleCategory {
    IMMUNE,       
    SEAL,         
     
     
     
     
    HIT_INVALID_ATTACK,     
    HIT_INVALID_ATTRIBUTE,  
    REFLECT,      
     
     
     
     
     
     
     
     
     
     
     
    PENETRATE_ATTACK,      
    PENETRATE_ATTRIBUTE,   
     
     
     
     
     
    OFF_FIELD_PROTECT,
     
     
     
     
     
     
     
     
     
    ANOMALY_POOL_MOD,
     
     
     
     
     
     
     
     
    SKILL_BAN,
     
     
     
     
     
     
     
     
     
     
     
     
    ATTACH_BAN,
     
     
     
     
     
     
     
     
     
    SWITCH_LOCK,
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    ATTACK_NULLIFY,
     
     
     
     
     
     
    POTION_BACKLASH,
     
     
     
     
     
     
     
     
    ARMOR_SUPPRESS,
     
     
     
     
     
     
     
     
     
     
     
     
     
    CHANCE_GATE,
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    CARRIER,
     
     
     
     
     
     
     
     
     
    LEAVE_CAUSE_RECLASS,
     
     
     
     
     
     
     
     
     
     
     
     
     
    ATTACH_PIERCE,
    ANOMALY_REFLECT_COUNTS,   
};

inline bool is_immunity_category(RuleCategory c) {
    return c == RuleCategory::IMMUNE || c == RuleCategory::ANOMALY_REFLECT_COUNTS;
}

 
 
 
 
 
inline bool is_pure_query_category(RuleCategory c) {
    return c == RuleCategory::IMMUNE || c == RuleCategory::SKILL_BAN
        || c == RuleCategory::ATTACH_BAN || c == RuleCategory::SWITCH_LOCK
        || c == RuleCategory::POTION_BACKLASH || c == RuleCategory::ARMOR_SUPPRESS
        || c == RuleCategory::CHANCE_GATE || c == RuleCategory::CARRIER
        || c == RuleCategory::LEAVE_CAUSE_RECLASS || c == RuleCategory::ATTACH_PIERCE;
}

 
 
 
 
inline bool is_undeletable_category(RuleCategory c) {
    return is_immunity_category(c) || c == RuleCategory::SKILL_BAN
        || c == RuleCategory::ATTACH_BAN;
}

 
 
 
 
 
inline constexpr bool kReclassSubjectToOfffieldBlock = false;

 
 
 
inline constexpr int kPierceAnomaly  = 1 << 0;    
inline constexpr int kPierceStatDrop = 1 << 1;    
inline constexpr int kPiercePink     = 1 << 2;    
 
 
 
 
inline constexpr int kPierceResistBoost = 1 << 3;
inline constexpr int kPierceFixed = 1 << 4;
inline constexpr int kPiercePercent = 1 << 5;
inline constexpr int kPierceMaskKnown = kPierceFixed | kPiercePercent | kPierceAnomaly | kPierceStatDrop | kPiercePink
                                       | kPierceResistBoost;

inline bool is_penetrate_category(RuleCategory c) {    return c == RuleCategory::PENETRATE_ATTACK || c == RuleCategory::PENETRATE_ATTRIBUTE;
}

 
inline RuleCategory hit_invalid_category_for(bool is_attribute_skill) {
    return is_attribute_skill ? RuleCategory::HIT_INVALID_ATTRIBUTE
                              : RuleCategory::HIT_INVALID_ATTACK;
}
inline bool is_hit_invalid_category(RuleCategory c) {
    return c == RuleCategory::HIT_INVALID_ATTACK || c == RuleCategory::HIT_INVALID_ATTRIBUTE;
}

 
 
enum class SealKind {
    SEAL_ATTACK,         
    SEAL_ALL,            
    SEAL_ATTRIBUTE,      
    SEAL_ATTRIBUTE_HIT,  
};

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
enum class ImmunityTier {
    Ancient = 0,   
    Modern = 1,    
};

 
 
using ImmunityRoll = std::function<bool(BattleContext*, int)>;

struct RuleTicket {
     
    int source_owner = -1;          
    int source_slot = -1;           
    int source_effect_id = -1;      
    EffectScope scope = EffectScope::ON_STAGE;   
    int source_id = 0;              
    int immunity_alias = 0;         
    int source_valid_id = 0;        
                                    
    bool switch_lock_on_source = false;  
    bool breakable = false;         
                                    

     
    int target = -1;                

     
    RuleCategory category = RuleCategory::SEAL;
    int subtype = 0;                

     
    uint64_t coverage = 0;          
    uint64_t anomaly_mask = 0;      
    bool soul = false;              
    int tier = static_cast<int>(ImmunityTier::Modern);   
                                   

     
    bool penetrable = true;         
     
     
     
     
     
     
     
    bool consumed_when_pierced = false;
     
     
     
     
     
     
     
     
    std::function<bool(BattleContext*, int user, int power, bool is_attribute_skill)> condition;

     
    int remaining_counts = 0;       
    int remaining_rounds = 0;       
    bool covers_previous = false;   
    int register_round = 0;         

     
     
    bool pen_ignore_attack_immunity = false;
    bool pen_ignore_damage_limit = false;
    int  pen_level = 0;

     
     
    std::function<std::vector<int>(BattleContext*, const std::vector<int>&)> pool_mod;

     
     
     
     
    int chance_threshold_pct = 50;
    int chance_below_result = 0;     
    int chance_above_result = -1;    
    uint32_t chance_source_mask = 0;   

     
     
     
     
     
    std::function<bool(const BattleContext*, int status_id)> anomaly_condition;
    ImmunityRoll anomaly_roll;

     
     
     
     
     
    bool reclass_offfield_exempt = true;

     
     
     
     
     
    int attach_pierce_mask = 0;

    bool is_round_type() const { return remaining_rounds > 0; }
    bool responds_to(bool is_attribute_skill) const {
        switch (static_cast<SealKind>(subtype)) {
            case SealKind::SEAL_ATTACK:        return !is_attribute_skill;
            case SealKind::SEAL_ATTRIBUTE:
            case SealKind::SEAL_ATTRIBUTE_HIT: return is_attribute_skill;
            case SealKind::SEAL_ALL:           return true;
        }
        return false;
    }
    bool is_hit_invalid_seal() const {
        return category == RuleCategory::SEAL
            && static_cast<SealKind>(subtype) == SealKind::SEAL_ATTRIBUTE_HIT;
    }
};

 
enum class SkillInvalidNotifyResult {
    NONE,         
    INVALID,      
    HIT_INVALID,  
};

class RuleCenter {
public:
    RuleCenter() = default;
    RuleCenter(const RuleCenter&) = delete;
    RuleCenter& operator=(const RuleCenter&) = delete;

     
     
     
     
     
     
     
     
     
    int grant_immune(int owner, int type, uint64_t coverage, uint64_t anomaly_mask,
                     int duration_rounds, int register_round, int source_id,
                     bool soul, EffectScope scope, int source_slot,
                     int counts = 0, int source_effect_id = -1,
                     int tier = static_cast<int>(ImmunityTier::Modern),
                     std::function<bool(const BattleContext*, int)> condition = nullptr,
                     ImmunityRoll roll = nullptr,
                     bool breakable = false, int source_valid_id = 0) {
        if (owner < 0 || owner > 1 || source_id < 0) {
            return -1;
        }
         
         
        const bool by_handle = is_immunity_handle(source_id);
        const int alias = by_handle ? 0 : source_id;
        if (source_id > 0) {
            for (RuleTicket& t : all_) {
                if (t.category == RuleCategory::IMMUNE && t.source_owner == owner
                    && (by_handle ? (t.source_id == source_id && !window_expired(t, register_round))
                                  : t.immunity_alias == alias)) {
                    refresh_window(t, register_round, duration_rounds);
                    t.remaining_counts = counts;    
                    t.coverage = coverage;
                    t.anomaly_mask = anomaly_mask;
                    t.anomaly_condition = std::move(condition);
                    t.anomaly_roll = std::move(roll);
                    t.soul = soul;
                    const bool was_breakable = t.breakable;
                    t.scope = scope;
                    t.source_slot = source_slot;
                    t.tier = tier;
                    t.breakable = breakable;
                    t.source_valid_id = breakable ? source_valid_id : 0;
                    if (breakable || was_breakable) recount();
                    return t.source_id;
                }
            }
        }
         
         
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::IMMUNE
                && t.source_owner == owner && t.source_effect_id == source_effect_id
                && t.subtype == type && !(by_handle && window_expired(t, register_round))) {
                refresh_window(t, register_round, duration_rounds);
                t.remaining_counts = counts;
                t.coverage = coverage;
                t.anomaly_mask = anomaly_mask;
                t.anomaly_condition = std::move(condition);
                t.anomaly_roll = std::move(roll);
                t.soul = soul;
                const bool was_breakable = t.breakable;
                t.scope = scope;
                t.source_slot = source_slot;
                t.tier = tier;
                t.breakable = breakable;
                t.source_valid_id = breakable ? source_valid_id : 0;
                if (breakable || was_breakable) recount();
                return t.source_id;
            }
        }
         
        const int sid = kImmunityHandleBase + allocate_source_id();
        RuleTicket t;
        t.source_owner = owner;
        t.source_slot = source_slot;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.source_id = sid;
        t.immunity_alias = alias;
        t.target = owner;               
        t.category = RuleCategory::IMMUNE;
        t.subtype = type;
        t.coverage = coverage;
        t.anomaly_mask = anomaly_mask;
        t.anomaly_condition = std::move(condition);
        t.anomaly_roll = std::move(roll);
        t.remaining_rounds = duration_rounds;   
        t.remaining_counts = counts;            
        t.register_round = register_round;
        t.soul = soul;
        t.tier = tier;
        t.breakable = breakable;
        t.source_valid_id = breakable ? source_valid_id : 0;
        all_.push_back(std::move(t));
        if (breakable) recount();
        return sid;
    }

     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    bool consume_immune(int target, int type, uint64_t timing_bit, int current_round,
                        int status_id = 0, int soul_filter = -1,
                        int tier_filter = -1, const BattleContext* ctx = nullptr,
                        bool consume_all = false, BattleContext* resolution = nullptr, bool team_only = false) {
        if (target < 0 || target > 1) {
            return false;
        }
        bool consumed = false;
        for (std::size_t i = 0; i < all_.size();) {
            RuleTicket& t = all_[i];
            if (team_only && t.scope != EffectScope::TEAM) { ++i; continue; }
            if (t.remaining_counts <= 0
                || !matches_immunity(t, target, type, timing_bit, current_round, status_id,
                                     soul_filter, tier_filter, ctx, resolution)) {
                ++i;
                continue;
            }
            --t.remaining_counts;
            consumed = true;
            if (t.remaining_counts <= 0) {
                all_.erase(all_.begin() + static_cast<std::vector<RuleTicket>::difference_type>(i));
                continue;    
            }
            if (!consume_all) {
                return true;    
            }
            ++i;
        }
        return consumed;
    }

    struct AnomalyProtection {
        bool blocked = false;
        std::size_t reflections = 0;
    };

     
     
    AnomalyProtection resolve_anomaly_protection(int target, uint64_t timing_bit, int current_round,
                                                 int status_id, int tier_filter,
                                                 BattleContext* ctx, bool pierced, bool can_reflect) {
        AnomalyProtection result;
        if (target < 0 || target > 1 || (pierced && !can_reflect)) {
            return result;
        }
        constexpr int type = static_cast<int>(ImmunityType::ANOMALY);
        std::vector<std::size_t> counted;
        for (std::size_t i = 0; i < all_.size(); ++i) {
            const RuleTicket& t = all_[i];
            const bool reflects = t.category == RuleCategory::ANOMALY_REFLECT_COUNTS;
            if (t.remaining_counts <= 0 || (pierced && !reflects)) continue;
            if (!matches_immunity(t, target, type, timing_bit, current_round, status_id,
                                   0, tier_filter, ctx, ctx)) {
                continue;
            }
            counted.push_back(i);
            if (can_reflect && reflects) ++result.reflections;
        }
         
        result.blocked = !pierced && (!counted.empty()
            || is_immune_window(target, type, timing_bit, current_round, status_id,
                                 0, tier_filter, ctx, ctx));
         
        if (can_reflect && (result.blocked || pierced) && has_reflect(target, current_round)) {
            ++result.reflections;
        }
         
        for (auto it = counted.rbegin(); it != counted.rend(); ++it) {
            if (--all_[*it].remaining_counts == 0) {
                all_.erase(all_.begin() + static_cast<std::vector<RuleTicket>::difference_type>(*it));
            }
        }
        return result;
    }
     
     
     
     
     
     
     
    int grant_penetrate(int source_owner, RuleCategory category, int target, int level,
                        bool ignore_attack_immunity, bool ignore_damage_limit,
                        int counts, int rounds, int register_round,
                        EffectScope scope = EffectScope::ON_STAGE,
                        int source_effect_id = -1, int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1
            || !is_penetrate_category(category) || (counts <= 0 && rounds <= 0)) {
            return 0;
        }
        const int sid = allocate_source_id();
        for (RuleTicket& t : all_) {
            if (t.category == category && t.source_owner == source_owner
                && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.scope = scope;
                t.remaining_counts = counts;
                refresh_window(t, register_round, rounds);
                t.pen_level = level;
                t.pen_ignore_attack_immunity = ignore_attack_immunity;
                t.pen_ignore_damage_limit = ignore_damage_limit;
                t.source_valid_id = source_valid_id;
                t.source_id = sid;
                recount();
                return sid;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = category;
        t.remaining_counts = counts;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.pen_level = level;
        t.pen_ignore_attack_immunity = ignore_attack_immunity;
        t.pen_ignore_damage_limit = ignore_damage_limit;
        t.source_valid_id = source_valid_id;
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }

     
    struct PenetrationQuery {
        bool valid = false;
        bool ignore_attack_immunity = false;
        bool ignore_damage_limit = false;
        int level = 0;
    };

     
    PenetrationQuery query_penetrate(int target, RuleCategory category,
                                     int current_round) const {
        PenetrationQuery q;
        if (target < 0 || target > 1 || !is_penetrate_category(category)) {
            return q;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != category || t.target != target) continue;
            if (!window_active(t, current_round)) {
                continue;   
            }
            q.valid = true;
            q.ignore_attack_immunity |= t.pen_ignore_attack_immunity;
            q.ignore_damage_limit |= t.pen_ignore_damage_limit;
            q.level = std::max(q.level, t.pen_level);
        }
        return q;
    }

     
    int count_penetrate(int target, RuleCategory category) const {
        int n = 0;
        for (const RuleTicket& t : all_) {
            if (t.category == category && t.target == target) {
                ++n;
            }
        }
        return n;
    }

     
     
    bool consume_penetrate(int target, RuleCategory category, int current_round) {
        if (target < 0 || target > 1 || !is_penetrate_category(category)) {
            return false;
        }
        for (auto it = all_.begin(); it != all_.end(); ++it) {
            RuleTicket& t = *it;
            if (t.category != category || t.target != target) continue;
            if (t.remaining_counts <= 0) continue;    
            if (!window_active(t, current_round)) {
                continue;
            }
            --t.remaining_counts;
            if (t.remaining_counts <= 0) {
                all_.erase(it);
            }
            return true;
        }
        return false;
    }

     
     
    int grant_seal(int source_owner, int source_slot, int source_effect_id, int target,
                    SealKind kind, int counts, int rounds, bool penetrable,
                    EffectScope scope = EffectScope::ON_STAGE,
                    std::function<bool(BattleContext*, int, int, bool)> condition = nullptr,
                    int source_valid_id = 0,
                    bool consumed_when_pierced = false, int start_round = 0) {
         
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1
            || (counts <= 0 && rounds <= 0)) {
            return 0;
        }
        const int sid = allocate_source_id();    
         
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::SEAL
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id
                && t.subtype == static_cast<int>(kind)) {
                t.target = target;
                t.source_slot = source_slot;
                t.scope = scope;
                t.remaining_counts = counts;
                refresh_window(t, start_round, rounds);
                t.penetrable = penetrable;
                t.consumed_when_pierced = consumed_when_pierced;
                t.condition = std::move(condition);
                t.source_valid_id = source_valid_id;   
                t.source_id = sid;
                recount();
                return sid;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_slot = source_slot;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::SEAL;
        t.subtype = static_cast<int>(kind);
        t.penetrable = penetrable;
        t.consumed_when_pierced = consumed_when_pierced;
        t.remaining_counts = counts;
        t.remaining_rounds = rounds;
        t.register_round = start_round;
        t.condition = std::move(condition);
        t.source_valid_id = source_valid_id;
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }

     
     
     
     
     
     
     
    int grant_armor_suppress(int source_owner, int target, int source_effect_id,
                             std::function<bool(BattleContext*, int, int, bool)> condition) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return 0;
        }
        const int sid = allocate_source_id();
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ARMOR_SUPPRESS
                && t.source_owner == source_owner
                && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.condition = std::move(condition);
                t.source_id = sid;
                recount();
                return sid;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.target = target;
        t.category = RuleCategory::ARMOR_SUPPRESS;
        t.scope = EffectScope::ON_STAGE;
        t.penetrable = false;         
        t.remaining_counts = 0;       
        t.remaining_rounds = 0;       
        t.condition = std::move(condition);
        t.source_valid_id = 0;        
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }

     
     
     
    void grant_hit_invalid(int target, int source_slot, int source_effect_id, int mode,
                           int count, bool is_attribute_skill,
                           EffectScope scope = EffectScope::ON_STAGE,
                           int source_valid_id = 0, int rounds = 0, int start = 0) {
        if (target < 0 || target > 1 || (count <= 0 && rounds <= 0)) {
            return;
        }
        const RuleCategory category = hit_invalid_category_for(is_attribute_skill);
        for (RuleTicket& t : all_) {
            if (t.category == category
                && t.source_owner == target && t.source_effect_id == source_effect_id
                && t.subtype == mode) {
                t.source_slot = source_slot;
                t.scope = scope;
                t.remaining_counts = count;
                refresh_window(t, start, rounds);
                recount();
                t.source_valid_id = source_valid_id;
                return;
            }
        }
        RuleTicket t;
        t.source_owner = target;       
        t.source_slot = source_slot;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = category;
        t.subtype = mode;
        t.remaining_rounds = rounds;
        t.register_round = start;
        t.remaining_counts = count;
        t.source_valid_id = source_valid_id;
        all_.push_back(std::move(t));
        if (rounds > 0) recount();
    }

    void revoke(int source_id) {
        if (source_id <= 0) return;
         
         
        if (std::erase_if(all_, [source_id](const RuleTicket& t) { return t.source_id == source_id; }))
            recount();
    }

     
    void revoke_immunity(int owner, int source_id) {
        if (source_id <= 0) return;
        if (is_immunity_handle(source_id)) {
            revoke(source_id);
            return;
        }
        if (owner < 0 || owner > 1) return;
        const bool had_breakable = std::any_of(all_.begin(), all_.end(), [owner, source_id](const RuleTicket& t) {
            return t.category == RuleCategory::IMMUNE && t.source_owner == owner
                && t.immunity_alias == source_id && t.breakable;
        });
        std::erase_if(all_, [owner, source_id](const RuleTicket& t) {
            return t.category == RuleCategory::IMMUNE && t.source_owner == owner
                && t.immunity_alias == source_id;
        });
        if (had_breakable) recount();
    }

    bool is_immune(int target, int type, uint64_t timing_bit, int current_round,
                   int status_id = 0, int soul_filter = -1,
                   int tier_filter = -1, const BattleContext* ctx = nullptr,
                   BattleContext* resolution = nullptr, bool team_only = false) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (team_only && t.scope != EffectScope::TEAM) continue;
            if (matches_immunity(t, target, type, timing_bit, current_round, status_id,
                                 soul_filter, tier_filter, ctx, resolution)) {
                return true;
            }
        }
        return false;
    }
    bool is_immune_effect(int target, int type, uint64_t timing_bit,
                          int current_round, int status_id = 0,
                          int tier_filter = -1, const BattleContext* ctx = nullptr) const {
        return is_immune(target, type, timing_bit, current_round, status_id,  0,
                         tier_filter, ctx);
    }
    bool is_immune_soul(int target, int type, uint64_t timing_bit,
                        int current_round, int status_id = 0,
                        int tier_filter = -1, const BattleContext* ctx = nullptr) const {
        return is_immune(target, type, timing_bit, current_round, status_id,  1,
                         tier_filter, ctx);
    }

     
     
     
     
    bool is_immune_window(int target, int type, uint64_t timing_bit, int current_round,
                          int status_id = 0, int soul_filter = -1,
                          int tier_filter = -1, const BattleContext* ctx = nullptr,
                          BattleContext* resolution = nullptr) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category == RuleCategory::IMMUNE && t.remaining_counts == 0
                && matches_immunity(t, target, type, timing_bit, current_round, status_id,
                                    soul_filter, tier_filter, ctx, resolution)) {
                return true;
            }
        }
        return false;
    }

     
     
     
     
     
     
     
    SkillInvalidNotifyResult notify(BattleContext* ctx, int user, bool is_attribute_skill,
                                    int power, bool ignore_attack_immunity,
                                    int current_round = 0,
                                    const std::function<void(int, int, int, bool)>& on_armor_resolved = nullptr) {
        if (user < 0 || user > 1) {
            return SkillInvalidNotifyResult::NONE;
        }
         
         
         
         
        if (is_attribute_skill && is_skill_ban(user, current_round)) {
            return SkillInvalidNotifyResult::INVALID;
        }
        bool any_invalid = false;
        bool any_hit_invalid = false;
        for (auto it = all_.begin(); it != all_.end();) {
            RuleTicket& t = *it;
            if (t.category != RuleCategory::SEAL || t.target != user) {
                ++it;
                continue;
            }
            if (!window_active(t, current_round) || !t.responds_to(is_attribute_skill)) {
                ++it;
                continue;
            }
            if (t.condition && !t.condition(ctx, user, power, is_attribute_skill)) {
                ++it;
                continue;
            }
             
             
             
             
             
             
             
            if (t.penetrable) {
                const RuleTicket* matched_marker = nullptr;
                for (const RuleTicket& m : all_) {
                    if (m.category != RuleCategory::ARMOR_SUPPRESS
                        || m.target != t.source_owner
                        || window_expired(m, current_round)) {
                        continue;
                    }
                    if (m.condition && !m.condition(ctx, user, power, is_attribute_skill)) {
                        continue;
                    }
                    matched_marker = &m;
                    break;    
                }
                if (matched_marker != nullptr) {
                    if (on_armor_resolved) {
                        on_armor_resolved(matched_marker->source_effect_id,
                                          matched_marker->source_owner,
                                          matched_marker->source_id,
                                           false);
                    }
                    ++it;
                    continue;    
                }
            }
            if (t.penetrable && ignore_attack_immunity) {
                 
                 
                 
                 
                const int grant_id = t.source_id;
                const int effect_id = t.source_effect_id;
                const int holder = t.source_owner;
                if (t.consumed_when_pierced && t.remaining_counts > 0) {
                    --t.remaining_counts;
                    if (t.remaining_counts <= 0) {
                        it = all_.erase(it);
                        if (on_armor_resolved) {
                            on_armor_resolved(effect_id, holder, grant_id,  false);
                        }
                        continue;
                    }
                }
                if (on_armor_resolved) {
                    on_armor_resolved(effect_id, holder, grant_id,  false);
                }
                ++it;
                continue;
            }
            if (on_armor_resolved) {
                on_armor_resolved(t.source_effect_id, t.source_owner, t.source_id,  true);
            }
            if (t.is_hit_invalid_seal()) {
                any_hit_invalid = true;
            } else {
                any_invalid = true;
            }
            if (t.remaining_counts > 0) {
                --t.remaining_counts;
                if (t.remaining_counts <= 0) {
                    it = all_.erase(it);
                    continue;
                }
            }
            ++it;   
        }
        if (any_invalid) {
            return SkillInvalidNotifyResult::INVALID;
        }
        if (any_hit_invalid) {
            return SkillInvalidNotifyResult::HIT_INVALID;
        }
        return SkillInvalidNotifyResult::NONE;
    }

     
    int grant_reflect_counts(int owner, int source_slot, int source_effect_id, int counts,
                             EffectScope scope = EffectScope::ON_STAGE) {
        if (owner < 0 || owner > 1 || counts <= 0) return 0;
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ANOMALY_REFLECT_COUNTS && t.source_owner == owner
                && t.source_effect_id == source_effect_id) {
                t.remaining_counts = counts;
                t.scope = scope;
                t.source_slot = source_slot;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = owner;
        t.source_slot = source_slot;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.source_id = kImmunityHandleBase + allocate_source_id();
        t.target = owner;
        t.category = RuleCategory::ANOMALY_REFLECT_COUNTS;
        t.subtype = static_cast<int>(ImmunityType::ANOMALY);
        t.coverage = ~uint64_t{0};
        t.remaining_counts = counts;
        const int sid = t.source_id;
        all_.push_back(std::move(t));
        return sid;
    }

    void grant_reflect(int source_owner, int source_slot, int source_effect_id, int target,
                       int rounds, EffectScope scope = EffectScope::ON_STAGE,
                       int source_valid_id = 0, int start_round = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return;
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_slot = source_slot;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::REFLECT;
        t.remaining_rounds = rounds;    
        t.register_round = start_round;
        t.source_valid_id = source_valid_id;
        all_.push_back(std::move(t));
        recount();
    }
    bool has_reflect(int target, int current_round = -1) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category == RuleCategory::REFLECT && t.target == target
                && (current_round < 0 || window_active(t, current_round))) {
                return true;
            }
        }
        return false;
    }

     
     
     
     
     
    int grant_off_field_protect(int source_owner, int source_effect_id, int target,
                                EffectScope scope = EffectScope::TEAM,
                                int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::OFF_FIELD_PROTECT
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.scope = scope;
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::OFF_FIELD_PROTECT;
        t.source_valid_id = source_valid_id;
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        return sid;
    }
     
     
    bool has_off_field_protect(int side) const {
        if (side < 0 || side > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::OFF_FIELD_PROTECT) continue;
            if (t.target == -1 || t.target == side) {
                return true;
            }
        }
        return false;
    }

     
     
     
     
    int grant_anomaly_pool_mod(
        int source_owner, int source_effect_id,
        std::function<std::vector<int>(BattleContext*, const std::vector<int>&)> fn,
        EffectScope scope = EffectScope::TEAM, int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || !fn) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ANOMALY_POOL_MOD
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.pool_mod = std::move(fn);
                t.scope = scope;
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.category = RuleCategory::ANOMALY_POOL_MOD;
        t.source_valid_id = source_valid_id;
        t.pool_mod = std::move(fn);
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        return sid;
    }

     
     
     
     
    std::vector<int> resolve_anomaly_pool(BattleContext* ctx,
                                          const std::vector<int>& base_pool) const {
        std::vector<int> pool = base_pool;
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::ANOMALY_POOL_MOD || !t.pool_mod) {
                continue;
            }
            pool = t.pool_mod(ctx, pool);
        }
        std::vector<int> out;
        for (int id : pool) {
            if (std::find(out.begin(), out.end(), id) == out.end()) {
                out.push_back(id);
            }
        }
        return out;
    }

     
     
     
     
     
     
    int grant_skill_ban(int source_owner, int source_effect_id, int target,
                        int rounds, int register_round,
                        EffectScope scope = EffectScope::ON_STAGE, int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::SKILL_BAN
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.scope = scope;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::SKILL_BAN;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;    
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
    bool is_skill_ban(int target, int current_round) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::SKILL_BAN || t.target != target) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
    int grant_switch_lock(int source_owner, int source_effect_id, int target,
                          int rounds, int register_round,
                          EffectScope scope = EffectScope::ON_STAGE, int source_valid_id = 0,
                          bool on_source = false) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::SWITCH_LOCK && t.target == target
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.switch_lock_on_source = on_source;
                t.target = target;
                t.scope = scope;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::SWITCH_LOCK;
        t.switch_lock_on_source = on_source;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;    
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
    bool is_switch_locked(int target, int current_round) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::SWITCH_LOCK || t.target != target) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
     
     
     
     
     
     
     
     
     
     
    int grant_leave_cause_reclass(
        int source_owner, int source_effect_id,
        std::function<bool(BattleContext*, int, int, bool)> condition,
        EffectScope scope = EffectScope::TEAM,
        bool outfield_block_exempt = !kReclassSubjectToOfffieldBlock) {
        if (source_owner < 0 || source_owner > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::LEAVE_CAUSE_RECLASS
                && t.source_owner == source_owner
                && t.source_effect_id == source_effect_id) {
                t.scope = scope;
                t.condition = std::move(condition);
                t.reclass_offfield_exempt = outfield_block_exempt;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.source_slot = -1;
        t.scope = scope;
        t.target = -1;    
        t.category = RuleCategory::LEAVE_CAUSE_RECLASS;
        t.remaining_rounds = 0;    
        t.register_round = 0;
        t.source_valid_id = 0;
        t.condition = std::move(condition);
        t.reclass_offfield_exempt = outfield_block_exempt;
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
     
     
     
     
    bool has_leave_cause_reclass(
        BattleContext* ctx, int current_round,
        const std::function<bool(BattleContext*, int, int)>& outfield_gate = nullptr) const {
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::LEAVE_CAUSE_RECLASS) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;
            }
            if (t.condition && !t.condition(ctx,  0,  0,
                                             false)) {
                continue;    
            }
            if (!t.reclass_offfield_exempt
                && (!outfield_gate
                    || !outfield_gate(ctx, t.source_owner, t.source_effect_id))) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
     
    int grant_attach_pierce(
        int source_owner, int source_effect_id, int category_mask,
        std::function<bool(BattleContext*, int, int, bool)> condition,
        EffectScope scope = EffectScope::TEAM) {
        if (source_owner < 0 || source_owner > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ATTACH_PIERCE
                && t.source_owner == source_owner
                && t.source_effect_id == source_effect_id) {
                t.scope = scope;
                t.attach_pierce_mask = category_mask;
                t.condition = std::move(condition);
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.source_slot = -1;
        t.scope = scope;
        t.target = source_owner;    
        t.category = RuleCategory::ATTACH_PIERCE;
        t.remaining_rounds = 0;    
        t.register_round = 0;
        t.source_valid_id = 0;
        t.attach_pierce_mask = category_mask;
        t.condition = std::move(condition);
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
     
     
    bool has_attach_pierce(BattleContext* ctx, int actor, int category_bit,
                           int current_round) const {
        if (actor < 0 || actor > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::ATTACH_PIERCE || t.source_owner != actor) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;
            }
            if (t.condition && !t.condition(ctx,  0,  0,
                                             false)) {
                continue;
            }
            if ((t.attach_pierce_mask & category_bit) == 0) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
     
    int grant_carrier(int owner, int source_effect_id, int rounds, int register_round,
                      EffectScope scope = EffectScope::ON_STAGE, int source_valid_id = 0) {
        if (owner < 0 || owner > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::CARRIER
                && t.source_owner == owner && t.source_effect_id == source_effect_id) {
                t.target = owner;
                t.scope = scope;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = owner;    
        t.category = RuleCategory::CARRIER;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
     
     
    bool has_carrier(int owner, int source_effect_id, int current_round) const {
        if (owner < 0 || owner > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::CARRIER || t.target != owner
                || t.source_effect_id != source_effect_id) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
    int grant_potion_backlash(int source_owner, int source_effect_id, int target,
                              int rounds, int register_round,
                              EffectScope scope = EffectScope::ON_STAGE,
                              int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::POTION_BACKLASH
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.scope = scope;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::POTION_BACKLASH;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
    bool has_potion_backlash(int target, int current_round) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::POTION_BACKLASH || t.target != target) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
    int grant_attack_nullify(int source_owner, int source_effect_id, int target,
                             int rounds, int register_round,
                             EffectScope scope = EffectScope::ON_STAGE,
                             int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ATTACK_NULLIFY
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id) {
                t.target = target;
                t.scope = scope;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::ATTACK_NULLIFY;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
     
     
    bool is_attack_nullified(int side, int current_round, bool hit_effects = false) const {
        if (side < 0 || side > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
             
            if (hit_effects && t.source_effect_id == 2426) continue;
            if (t.category != RuleCategory::ATTACK_NULLIFY || t.target != side) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
     
    static constexpr int kAttachBanAnomaly = 0;
    static constexpr int kAttachBanStatDrop = 1;
    int grant_attach_ban(int source_owner, int source_effect_id, int target, int subtype,
                         uint64_t coverage, int rounds, int register_round,
                         EffectScope scope = EffectScope::ON_STAGE, int source_valid_id = 0) {
        if (source_owner < 0 || source_owner > 1 || target < 0 || target > 1
            || (subtype != kAttachBanAnomaly && subtype != kAttachBanStatDrop)) {
            return 0;
        }
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::ATTACH_BAN
                && t.source_owner == source_owner && t.source_effect_id == source_effect_id
                && t.subtype == subtype) {
                t.target = target;
                t.scope = scope;
                t.coverage = coverage;
                refresh_window(t, register_round, rounds);
                t.source_valid_id = source_valid_id;
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = source_owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = target;
        t.category = RuleCategory::ATTACH_BAN;
        t.subtype = subtype;
        t.coverage = coverage;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = source_valid_id;    
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }
     
     
     
     
     
     
    bool has_attach_ban(int actor, int subtype, uint64_t timing_bit, int current_round) const {
        if (actor < 0 || actor > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::ATTACH_BAN || t.target != actor
                || t.subtype != subtype) {
                continue;
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            if (!(t.coverage & timing_bit)) {
                continue;    
            }
            return true;
        }
        return false;
    }

     
     
     
     
    int grant_chance_gate(int owner, int source_effect_id, ChanceTag tag, int threshold_pct,
                          int below_result, int above_result, uint32_t source_mask, int rounds,
                          int register_round, EffectScope scope = EffectScope::ON_STAGE) {
        if (owner < 0 || owner > 1) {
            return 0;
        }
        const int tag_value = static_cast<int>(tag);
        for (RuleTicket& t : all_) {
            if (t.category == RuleCategory::CHANCE_GATE && t.source_owner == owner
                && t.source_effect_id == source_effect_id && t.subtype == tag_value) {
                t.target = owner;
                t.scope = scope;
                t.chance_threshold_pct = threshold_pct;
                t.chance_below_result = below_result;
                t.chance_above_result = above_result;
                t.chance_source_mask = source_mask;
                refresh_window(t, register_round, rounds);
                return t.source_id;
            }
        }
        RuleTicket t;
        t.source_owner = owner;
        t.source_effect_id = source_effect_id;
        t.scope = scope;
        t.target = owner;                  
        t.category = RuleCategory::CHANCE_GATE;
        t.subtype = tag_value;
        t.chance_threshold_pct = threshold_pct;
        t.chance_below_result = below_result;
        t.chance_above_result = above_result;
        t.chance_source_mask = source_mask;
        t.remaining_rounds = rounds;
        t.register_round = register_round;
        t.source_valid_id = 0;             
        const int sid = allocate_source_id();
        t.source_id = sid;
        all_.push_back(std::move(t));
        recount();
        return sid;
    }

     
     
     
     
     
     
     
     
    int rewrite_anomaly_chance(int protected_side, int actor, int pct, ChanceTag tag,
                               ChanceSource source, int current_round) const {
        (void)actor;
        if (protected_side < 0 || protected_side > 1 || pct < 0) {
            return pct;
        }
        const uint32_t bit = chance_source_bit(source);
        const int tag_value = static_cast<int>(tag);
        int out = pct;
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::CHANCE_GATE || t.target != protected_side
                || t.subtype != tag_value) {
                continue;
            }
            if ((t.chance_source_mask & bit) == 0) {
                continue;    
            }
            if (!window_active(t, current_round)) {
                continue;    
            }
            if (out <= t.chance_threshold_pct) {
                if (t.chance_below_result >= 0) {
                    out = t.chance_below_result;
                }
            } else if (t.chance_above_result >= 0) {
                out = t.chance_above_result;
            }
        }
        return out;
    }

     
     
     
     
    void invalidate_stale(int source_owner, int current_epoch) {
        if (source_owner < 0 || source_owner > 1) {
            return;
        }
         
         
         
         
        std::erase_if(all_, [this, source_owner, current_epoch](RuleTicket& t) {
            if (round_side(t) != source_owner || t.scope != EffectScope::ON_STAGE) {
                return false;   
            }
            if ((!t.breakable && is_undeletable_category(t.category)) || !t.is_round_type()) {
                return false;   
            }
            return t.source_valid_id > 0 && t.source_valid_id < current_epoch;
        });
        recount();
    }

     
     
    std::optional<int> consume_hit_invalid(int defender, bool is_attribute_skill,
                                           int current_round = 0) {
        if (defender < 0 || defender > 1) {
            return std::nullopt;
        }
        const RuleCategory category = hit_invalid_category_for(is_attribute_skill);
        for (auto it = all_.begin(); it != all_.end(); ++it) {
            RuleTicket& t = *it;
            if (t.category != category || t.target != defender) {
                continue;
            }
            if (t.is_round_type()) {
                if (window_active(t, current_round)) return t.subtype;
                continue;
            }
            if (t.remaining_counts > 0) {
                const int mode = t.subtype;
                --t.remaining_counts;
                if (t.remaining_counts <= 0) {
                    all_.erase(it);
                }
                return mode;
            }
        }
        return std::nullopt;
    }

    void clear_on_stage(int source_owner, int source_slot) {
        if (source_owner < 0 || source_owner > 1) {
            return;
        }
         
         
         
        std::erase_if(all_, [this, source_owner, source_slot](const RuleTicket& t) {
             
            if (binding_side(t) != source_owner && round_side(t) != source_owner) return false;
            if (t.scope != EffectScope::ON_STAGE) return false;
            if (t.category == RuleCategory::SWITCH_LOCK) return true;    
            return source_slot == -1 || t.source_slot == -1 || t.source_slot == source_slot;
        });
        recount();
    }

     
    int round_side(const RuleTicket& t) const {
        return t.breakable ? 1 - t.source_owner : binding_side(t);
    }

    void clear_round_type(int source) {
        if (source < 0 || source > 1) {
            return;
        }
        std::erase_if(all_, [this, source](const RuleTicket& t) {
            return round_side(t) == source
                && (!is_undeletable_category(t.category) || t.breakable) && t.is_round_type();
        });
        recount();
    }

    void tick_rounds(int current_round) {
        std::erase_if(all_, [current_round](RuleTicket& t) {
            if (is_pure_query_category(t.category) || !t.is_round_type()
                || current_round < t.register_round) {
                return false;
            }
            --t.remaining_rounds;
            return t.remaining_rounds <= 0;
        });
        recount();
    }

    void cleanup(int current_round) {
        std::erase_if(all_, [this, current_round](const RuleTicket& t) {
            if (!is_pure_query_category(t.category)) {
                return false;
            }
            return window_expired(t, current_round);
        });
        recount();
    }

    void clear_all() {
        all_.clear();
        next_source_id_ = 1;
        recount();
    }

    bool empty() const { return all_.empty(); }
     
     
    int hit_invalid_remaining(int target, int skill_kind = -1) const {
        int sum = 0;
        for (const RuleTicket& t : all_) {
            if (!is_hit_invalid_category(t.category) || t.target != target) {
                continue;
            }
            if (skill_kind == 0 && t.category != RuleCategory::HIT_INVALID_ATTACK) {
                continue;
            }
            if (skill_kind == 1 && t.category != RuleCategory::HIT_INVALID_ATTRIBUTE) {
                continue;
            }
            sum += t.remaining_counts;
        }
        return sum;
    }
     
     
     
    bool has_seal_kind(int target, SealKind kind, int current_round) const {
        if (target < 0 || target > 1) {
            return false;
        }
        for (const RuleTicket& t : all_) {
            if (t.category != RuleCategory::SEAL || t.target != target) continue;
            if (static_cast<SealKind>(t.subtype) != kind) continue;
            if (!window_active(t, current_round)) {
                continue;   
            }
            return true;
        }
        return false;
    }

    bool has_round_type(int source) const {
        return source >= 0 && source <= 1 && round_count_[source] > 0;
    }
    std::size_t size() const { return all_.size(); }
    const std::vector<RuleTicket>& entries() const { return all_; }
     
     
    bool is_expired(const RuleTicket& t, int current_round) const {
        return window_expired(t, current_round);
    }

private:
     
     
    static constexpr int kImmunityHandleBase = 1 << 30;
    static bool is_immunity_handle(int id) { return id >= kImmunityHandleBase; }

    int allocate_source_id() {
        if (next_source_id_ >= kImmunityHandleBase - 1) {
            throw std::overflow_error("RuleCenter handle space exhausted");
        }
        return ++next_source_id_;
    }

    bool matches_immunity(const RuleTicket& t, int target, int type, uint64_t timing_bit,
                          int current_round, int status_id, int soul_filter, int tier_filter,
                          const BattleContext* ctx, BattleContext* resolution) const {
        if (!is_immunity_category(t.category) || t.target != target || t.subtype != type) return false;
        if (soul_filter >= 0 && (t.soul ? 1 : 0) != soul_filter) return false;
        if (tier_filter >= 0 && t.tier != tier_filter) return false;
        if (!(t.coverage & timing_bit) || !window_active(t, current_round)) return false;
        if (type == static_cast<int>(ImmunityType::ANOMALY) && t.anomaly_mask != 0
            && status_id >= 0 && !((t.anomaly_mask >> status_id) & 1u)) {
            return false;
        }
         
        if (t.anomaly_roll && !resolution) return false;
        if (t.anomaly_condition && (!ctx || !t.anomaly_condition(ctx, status_id))) return false;
        return !t.anomaly_roll || t.anomaly_roll(resolution, status_id);
    }

     
     
     
     
    bool window_expired(const RuleTicket& t, int current_round) const {
        return is_pure_query_category(t.category) && t.is_round_type()
            && current_round - t.register_round >= t.remaining_rounds;
    }

     
     
    void refresh_window(RuleTicket& t, int start, int rounds) {
        t.covers_previous = rounds > 0 && t.is_round_type() && start > 0
            && window_active(t, start - 1);
        t.register_round = start;
        t.remaining_rounds = rounds;
    }

     
    bool window_active(const RuleTicket& t, int current_round) const {
        return !t.is_round_type()
            || (current_round >= t.register_round - static_cast<int>(t.covers_previous)
                && !window_expired(t, current_round));
    }
     
     
     
     
     
     
    int binding_side(const RuleTicket& t) const {
        return t.category == RuleCategory::SWITCH_LOCK && !t.switch_lock_on_source ? t.target : t.source_owner;
    }
     
     
    void recount() {
        round_count_[0] = round_count_[1] = 0;
        for (const RuleTicket& t : all_) {
            if ((!is_undeletable_category(t.category) || t.breakable) && t.is_round_type()) {
                ++round_count_[round_side(t)];
            }
        }
    }
    friend class BattleClone;
    int next_source_id_ = 1;
    int round_count_[2]{0, 0};
    std::vector<RuleTicket> all_;
};

#endif  