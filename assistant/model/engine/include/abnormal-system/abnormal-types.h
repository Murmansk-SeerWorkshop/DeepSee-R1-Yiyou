#ifndef ABNORMAL_TYPES_H
#define ABNORMAL_TYPES_H

 
 
 
 
 
 
 
 
 
 
constexpr int kOfficialAbnormalStatusMaxId = 44;
constexpr int kOfficialAbnormalStatusSlotCount = kOfficialAbnormalStatusMaxId + 1;

enum class AbnormalStatusId : int {
    Paralysis = 0,               
    Poison = 1,                  
    Burn = 2,                    
    ParasitizeOpponent = 3,      
    Parasite = 4,                
    Frostbite = 5,               
    Fear = 6,                    
    Fatigue = 7,                 
    Sleep = 8,                   
    Petrify = 9,                 
    Confusion = 10,              
    Weakness = 11,               
    MountainGuardian = 12,       
    Flammable = 13,              
    Berserk = 14,                
    Icebound = 15,               
    Bleed = 16,                  
    Immunity = 17,               
    ImmunityII = 18,             
    Crippled = 19,               
    Blind = 20,                  
    AbnormalImmunity = 21,       
    Incinerate = 22,             
    Curse = 23,                  
    FlameCurse = 24,             
    DeathCurse = 25,             
    WeaknessCurse = 26,          
    Infection = 27,              
    Bind = 28,                   
    Distraction = 29,            
    Silence = 30,                
    Submission = 31,             
    Stasis = 32,                 
    StarBlessing = 33,           
    StarWisdom = 34,             
    Overclock = 35,              
     
     
    Boil = 36,                   
    Resolution = 37,             
    StarRedemption = 38,         
    Wandering = 39,              
    VoidFixation = 40,           
    Fanaticism = 41,             
    ThunderRelease = 42,         
    SlowFreeze = 43,             
    Yanmei = 44,                 
};

 
 
enum class AbnormalStatusKind : int {
    Control = 0,
    Debuff = 1,
    Special = 2,
    Unknown = -1,
};

inline bool is_valid_abnormal_status_id(int status_id) {
    return status_id >= 0 && status_id <= kOfficialAbnormalStatusMaxId;
}

inline int abnormal_status_id(AbnormalStatusId status_id) {
    return static_cast<int>(status_id);
}

inline const char* abnormal_status_name_cn(AbnormalStatusId status_id) {
    switch (status_id) {
        case AbnormalStatusId::Paralysis: return "麻痹";
        case AbnormalStatusId::Poison: return "中毒";
        case AbnormalStatusId::Burn: return "烧伤";
        case AbnormalStatusId::ParasitizeOpponent: return "寄生对手";
        case AbnormalStatusId::Parasite: return "寄生";
        case AbnormalStatusId::Frostbite: return "冻伤";
        case AbnormalStatusId::Fear: return "害怕";
        case AbnormalStatusId::Fatigue: return "疲惫";
        case AbnormalStatusId::Sleep: return "睡眠";
        case AbnormalStatusId::Petrify: return "石化";
        case AbnormalStatusId::Confusion: return "混乱";
        case AbnormalStatusId::Weakness: return "衰弱";
        case AbnormalStatusId::MountainGuardian: return "山神守护";
        case AbnormalStatusId::Flammable: return "易燃";
        case AbnormalStatusId::Berserk: return "狂暴";
        case AbnormalStatusId::Icebound: return "冰封";
        case AbnormalStatusId::Bleed: return "流血";
        case AbnormalStatusId::Immunity: return "免疫";
        case AbnormalStatusId::ImmunityII: return "免疫（第二槽）";
        case AbnormalStatusId::Crippled: return "瘫痪";
        case AbnormalStatusId::Blind: return "失明";
        case AbnormalStatusId::AbnormalImmunity: return "异常免疫";
        case AbnormalStatusId::Incinerate: return "焚烬";
        case AbnormalStatusId::Curse: return "诅咒";
        case AbnormalStatusId::FlameCurse: return "烈焰诅咒";
        case AbnormalStatusId::DeathCurse: return "致命诅咒";
        case AbnormalStatusId::WeaknessCurse: return "虚弱诅咒";
        case AbnormalStatusId::Infection: return "感染";
        case AbnormalStatusId::Bind: return "束缚";
        case AbnormalStatusId::Distraction: return "失神";
        case AbnormalStatusId::Silence: return "沉默";
        case AbnormalStatusId::Submission: return "臣服";
        case AbnormalStatusId::Stasis: return "凝滞";
        case AbnormalStatusId::StarBlessing: return "星赐";
        case AbnormalStatusId::StarWisdom: return "星哲";
        case AbnormalStatusId::Overclock: return "超频";
        case AbnormalStatusId::Boil: return "沸涌";
        case AbnormalStatusId::Resolution: return "砥砺";
        case AbnormalStatusId::StarRedemption: return "星赎";
        case AbnormalStatusId::Wandering: return "神游";
        case AbnormalStatusId::VoidFixation: return "空定";
        case AbnormalStatusId::Fanaticism: return "狂信";
        case AbnormalStatusId::ThunderRelease: return "雷解";
        case AbnormalStatusId::SlowFreeze: return "渐冻";
        case AbnormalStatusId::Yanmei: return "魇昧";
        default: return "未知异常";
    }
}

inline const char* abnormal_status_name_cn(int status_id) {
    if (!is_valid_abnormal_status_id(status_id)) {
        return "未知异常";
    }
    return abnormal_status_name_cn(static_cast<AbnormalStatusId>(status_id));
}

inline AbnormalStatusKind abnormal_status_kind(AbnormalStatusId status_id) {
    switch (status_id) {
        case AbnormalStatusId::Paralysis:
        case AbnormalStatusId::Fear:
        case AbnormalStatusId::Fatigue:
        case AbnormalStatusId::Sleep:
        case AbnormalStatusId::Petrify:
        case AbnormalStatusId::Icebound:
        case AbnormalStatusId::Crippled:
        case AbnormalStatusId::Incinerate:
        case AbnormalStatusId::Curse:
        case AbnormalStatusId::Infection:
            return AbnormalStatusKind::Control;
        case AbnormalStatusId::Poison:
        case AbnormalStatusId::Burn:
         
        case AbnormalStatusId::ParasitizeOpponent:
        case AbnormalStatusId::Parasite:
        case AbnormalStatusId::Frostbite:
        case AbnormalStatusId::Confusion:
        case AbnormalStatusId::Weakness:
        case AbnormalStatusId::Flammable:
        case AbnormalStatusId::Bleed:
        case AbnormalStatusId::Blind:
        case AbnormalStatusId::Bind:
        case AbnormalStatusId::Distraction:
        case AbnormalStatusId::Silence:
        case AbnormalStatusId::Submission:
        case AbnormalStatusId::Stasis:
         
        case AbnormalStatusId::Boil:
        case AbnormalStatusId::Yanmei:
            return AbnormalStatusKind::Debuff;
        case AbnormalStatusId::MountainGuardian:
        case AbnormalStatusId::Berserk:
        case AbnormalStatusId::Immunity:
        case AbnormalStatusId::ImmunityII:
        case AbnormalStatusId::AbnormalImmunity:
        case AbnormalStatusId::FlameCurse:
        case AbnormalStatusId::DeathCurse:
        case AbnormalStatusId::WeaknessCurse:
        case AbnormalStatusId::StarBlessing:
        case AbnormalStatusId::StarWisdom:
        case AbnormalStatusId::Overclock:
         
        case AbnormalStatusId::Resolution:
        case AbnormalStatusId::StarRedemption:
        case AbnormalStatusId::ThunderRelease:
        case AbnormalStatusId::SlowFreeze:
            return AbnormalStatusKind::Special;
         
        case AbnormalStatusId::Wandering:
        case AbnormalStatusId::VoidFixation:
        case AbnormalStatusId::Fanaticism:
            return AbnormalStatusKind::Control;
        default:
            return AbnormalStatusKind::Unknown;
    }
}

inline AbnormalStatusKind abnormal_status_kind(int status_id) {
    if (!is_valid_abnormal_status_id(status_id)) {
        return AbnormalStatusKind::Unknown;
    }
    return abnormal_status_kind(static_cast<AbnormalStatusId>(status_id));
}

 
 
 
 
 
 
 
 
 
 
inline bool is_subsidiary_abnormal_status(AbnormalStatusId status_id) {
    switch (status_id) {
        case AbnormalStatusId::MountainGuardian:     
        case AbnormalStatusId::Berserk:              
        case AbnormalStatusId::AbnormalImmunity:     
        case AbnormalStatusId::FlameCurse:           
        case AbnormalStatusId::DeathCurse:           
        case AbnormalStatusId::WeaknessCurse:        
        case AbnormalStatusId::StarBlessing:         
        case AbnormalStatusId::StarWisdom:           
        case AbnormalStatusId::Overclock:            
        case AbnormalStatusId::Resolution:           
        case AbnormalStatusId::StarRedemption:       
        case AbnormalStatusId::ThunderRelease:       
        case AbnormalStatusId::SlowFreeze:           
            return true;
        default:
            return false;
    }
}

 
inline bool is_effect_subsidiary_abnormal_status(AbnormalStatusId status_id) {
    return is_subsidiary_abnormal_status(status_id)
        && status_id != AbnormalStatusId::AbnormalImmunity;
}

inline bool is_control_abnormal_status(AbnormalStatusId status_id) {
    switch (status_id) {
        case AbnormalStatusId::Paralysis:
        case AbnormalStatusId::Fatigue:
        case AbnormalStatusId::Fear:
        case AbnormalStatusId::Sleep:
        case AbnormalStatusId::Petrify:
        case AbnormalStatusId::Infection:
        case AbnormalStatusId::Icebound:
        case AbnormalStatusId::Crippled:
        case AbnormalStatusId::Incinerate:
        case AbnormalStatusId::Curse:
         
        case AbnormalStatusId::Wandering:
        case AbnormalStatusId::VoidFixation:
        case AbnormalStatusId::Fanaticism:
            return true;
        default:
            return false;
    }
}

 
 
 
 
inline bool is_restriction_abnormal_status(AbnormalStatusId status_id) {
    return status_id == AbnormalStatusId::Crippled
        || status_id == AbnormalStatusId::Stasis
        || status_id == AbnormalStatusId::Yanmei;
}

 
inline bool abnormal_status_blocks_active_switch(AbnormalStatusId status_id) {
    return status_id == AbnormalStatusId::Crippled
        || status_id == AbnormalStatusId::Stasis;
}

 
 
constexpr int kFifthSkillSlot = 4;

 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kFaithTargetStorageKey = 517;

 
 
 
 
 
struct FaithTarget {
    int side = -1;    
    int slot = -1;
};

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
enum class AbnormalDamageTiming : int {
    None = 0,
    ActionStart = 1,       
    RoundReduction = 2,    
    OnExpire = 3,          
};

enum class AbnormalDamageTier : int {
    None = 0,
    TruePercent = 1,    
    Percent = 2,        
    Fixed = 3,          
};

struct AbnormalDamageProfile {
    AbnormalDamageTiming timing = AbnormalDamageTiming::None;
    AbnormalDamageTier tier = AbnormalDamageTier::None;
    int numerator = 0;     
    int denominator = 0;   
    int chance_pct = 100;  
    bool heal_opponent_equal = false;   
};

inline AbnormalDamageProfile abnormal_damage_profile(AbnormalStatusId status_id) {
    switch (status_id) {
         
        case AbnormalStatusId::Poison:       
        case AbnormalStatusId::Burn:         
        case AbnormalStatusId::Frostbite:    
            return {AbnormalDamageTiming::ActionStart, AbnormalDamageTier::TruePercent, 1, 8, 100, false};
        case AbnormalStatusId::Parasite:     
            return {AbnormalDamageTiming::ActionStart, AbnormalDamageTier::TruePercent, 1, 8, 100, true};
         
         
         
        case AbnormalStatusId::Bleed:
            return {AbnormalDamageTiming::ActionStart, AbnormalDamageTier::TruePercent, 80, 0, 100, false};
        case AbnormalStatusId::Confusion:
            return {AbnormalDamageTiming::ActionStart, AbnormalDamageTier::TruePercent, 50, 0, 5, false};
         
        case AbnormalStatusId::FlameCurse:   
        case AbnormalStatusId::Silence:      
            return {AbnormalDamageTiming::RoundReduction, AbnormalDamageTier::Percent, 1, 8, 100, false};
        case AbnormalStatusId::Bind:         
            return {AbnormalDamageTiming::OnExpire, AbnormalDamageTier::Percent, 1, 8, 100, false};
        default:
            return {};
    }
}

 
inline bool deals_damage_at_action_start(AbnormalStatusId status_id) {
    return abnormal_damage_profile(status_id).timing == AbnormalDamageTiming::ActionStart;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
enum class AbnormalDerivationGroup : int {
    None = 0,
    Single = 1,      
    CurseRoll = 2,   
};

 
 
 
 
constexpr int kAbilityLevelIndexAttack = 0;
constexpr int kAbilityLevelIndexSpecialAttack = 1;
constexpr int kAbilityLevelIndexSpeed = 4;
constexpr int kAbilityLevelIndexHit = 5;

 
 
 
 
 
inline int hit_level_accuracy_pct(int level) {
    if (level <= -6) return 25;
    if (level < 0) {
        static constexpr int kNegativeHitPct[7] = {100, 85, 70, 55, 45, 35, 25};
        return kNegativeHitPct[-level];
    }
    return 100 * (level + 2) / 2;
}

struct AbnormalDerivation {
    AbnormalDerivationGroup group = AbnormalDerivationGroup::None;
    int derived_id = -1;         
    int derived_rounds_min = 0;  
    int derived_rounds_max = 0;
     
    int stat_indices[2] = {-1, -1};
    int stat_deltas[2] = {0, 0};    
};

inline AbnormalDerivation abnormal_derivation(AbnormalStatusId status_id) {
    AbnormalDerivation d;
    switch (status_id) {
        case AbnormalStatusId::Icebound:
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Frostbite);
            d.stat_indices[0] = kAbilityLevelIndexSpeed;
            d.stat_deltas[0] = -1;
            return d;
        case AbnormalStatusId::Incinerate:
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Burn);
            d.stat_indices[0] = kAbilityLevelIndexHit;    
            d.stat_deltas[0] = -1;
            return d;
        case AbnormalStatusId::Curse:
            d.group = AbnormalDerivationGroup::CurseRoll;
            return d;
        case AbnormalStatusId::Infection:
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Poison);
            d.stat_indices[0] = kAbilityLevelIndexAttack;
            d.stat_deltas[0] = -1;
            d.stat_indices[1] = kAbilityLevelIndexSpecialAttack;
            d.stat_deltas[1] = -1;
            return d;
        case AbnormalStatusId::Overclock:
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Crippled);
            d.derived_rounds_min = 1;    
            d.derived_rounds_max = 2;
            return d;
         
        case AbnormalStatusId::Wandering:
             
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Distraction);
            return d;
        case AbnormalStatusId::VoidFixation:
             
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Silence);
            d.derived_rounds_min = 2;
            d.derived_rounds_max = 2;
            return d;
        case AbnormalStatusId::SlowFreeze:
             
            d.group = AbnormalDerivationGroup::Single;
            d.derived_id = static_cast<int>(AbnormalStatusId::Icebound);
            d.derived_rounds_min = 3;
            d.derived_rounds_max = 3;
            return d;
        default:
            return d;    
    }
}

#endif  
