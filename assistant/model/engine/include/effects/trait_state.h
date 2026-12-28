#ifndef TRAIT_STATE_H
#define TRAIT_STATE_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include <entities/common_trait.h>

 
 
 
enum class TraitKind {
    None = 0,
    InstantKill = 1,   
                   
                   
                   
    Hardness = 2,      
    Spirit = 3,        
                   
                   
                   
                   
    ExtraDamagePhysical = 4,   
                           
                           
                           
                           
    ExtraDamageSpecial = 5,    
    Dancer = 6,                
                           
                           
                           
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    ActivePoisonPhysical = 7,   
    ActivePoisonSpecial = 8,    
    PassivePoison = 9,          
     
     
     
     
    SingleElementAmp = 10,       
                            
                            
                            
                            
                            
                            
                            
                            
                            
    Absorb = 11,                 
                            
                            
    PassiveStatDrop = 12,        
                            
                            
                            
                            
    PassiveStatBoost = 13,       
                            
                            
                            
                            
                            
                            
     
     
    Unimplemented = 14,
     
     
     
     
     
     
     
    Tenacious = 15,   
                 
                 
                 
    Revival = 16,     
                 
     
     
     
    Precision = 17,      
                    
                    
    Evasion = 18,        
                    
                    
    CritBoost = 19,      
                    
                    
    CritImmunity = 20,   
                    
                    
    VoidDodge = 21,      
                    
                    
};

inline TraitKind trait_kind_from_name(const std::string& name) {
    if (name == "瞬杀") {
        return TraitKind::InstantKill;
    }
    if (name == "坚硬") {
        return TraitKind::Hardness;
    }
    if (name == "精神" || name == "强袭") {
        return TraitKind::Spirit;    
    }
    if (name == "强攻") {
        return TraitKind::ExtraDamagePhysical;
    }
    if (name == "强念") {
        return TraitKind::ExtraDamageSpecial;
    }
    if (name == "乱舞") {
        return TraitKind::Dancer;    
    }
    if (name == "静电" || name == "颤栗" || name == "战栗") {
        return TraitKind::ActivePoisonPhysical;
    }
    if (name == "火热" || name == "极寒") {
        return TraitKind::ActivePoisonSpecial;
    }
    if (name == "带电" || name == "高热" || name == "冰冷" || name == "阴森") {
        return TraitKind::PassivePoison;
    }
     
    if (name == "叶绿" || name == "流水" || name == "炎火" || name == "飞空"
        || name == "蓄电" || name == "机能" || name == "碎裂" || name == "平衡"
        || name == "冰霜" || name == "魔幻" || name == "战意" || name == "光环"
        || name == "黑夜" || name == "奇异" || name == "威严") {
        return TraitKind::SingleElementAmp;
    }
    if (name == "吸收") {
        return TraitKind::Absorb;
    }
    if (name == "反抗" || name == "反驳" || name == "忽略" || name == "草率"
        || name == "慌张") {
        return TraitKind::PassiveStatDrop;
    }
    if (name == "反击" || name == "抵抗" || name == "反攻" || name == "坚韧"
        || name == "借风") {
        return TraitKind::PassiveStatBoost;
    }
    if (name == "顽强") {
        return TraitKind::Tenacious;
    }
    if (name == "回神") {
        return TraitKind::Revival;
    }
    if (name == "精准") {
        return TraitKind::Precision;
    }
    if (name == "回避") {
        return TraitKind::Evasion;
    }
    if (name == "会心") {
        return TraitKind::CritBoost;
    }
    if (name == "免爆") {
        return TraitKind::CritImmunity;
    }
    if (name == "虚无") {
        return TraitKind::VoidDodge;
    }
    return TraitKind::None;
}

 
 
 
 
 
 
 
 
 
 
 
inline int trait_skill_type_from_official_code(int code) {
    switch (code) {
        case 1: return 0;    
        case 2: return 1;    
        case 4: return 2;    
        default: return -1;
    }
}

inline int trait_survive_prob_permille(int raw) {
    if (raw <= 0) {
        return 0;
    }
    return raw < 10 ? raw * 10 : raw;
}

 
 
 
 
 
 
 
 
 
inline int trait_stat_index_from_code(int code) {
    switch (code) {
        case 0: return 0;    
        case 1: return 2;    
        case 2: return 1;    
        case 3: return 3;    
        case 4: return 4;    
        default: return -1;
    }
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
struct EffectiveTrait {
    TraitKind kind = TraitKind::None;
    int idx = 0;               
    int star_level = 0;        
    int args[2] = {0, 0};      
    bool proc_forced = false;  
     
     
     
     
     
    bool proc_zeroed_le50 = false;
    bool copied = false;       
     
     
     
     
    int  proc_override_permille = -1;
     
     
    bool any_attack_type = false;
     
     
    bool modern_anomaly_channel = false;
};

inline EffectiveTrait effective_trait_from_common(const CommonTrait& trait) {
    EffectiveTrait t;
    t.kind = trait_kind_from_name(trait.name);
    t.idx = trait.id;
    t.star_level = trait.star_level;
    if (trait.args.size() > 0) {
        t.args[0] = trait.args[0];
    }
    if (trait.args.size() > 1) {
        t.args[1] = trait.args[1];
    }
    return t;
}

 
 
 
 
 
 
inline int trait_hardness_pct(int star_level) {
    static constexpr int kByStar[6] = {5, 6, 8, 10, 9, 10};
    if (star_level < 0 || star_level > 5) {
        return 0;
    }
    return kByStar[star_level];
}

 
inline int trait_proc_permille(const EffectiveTrait& t) {
    if (t.proc_override_permille >= 0) {
        return t.proc_override_permille;    
    }
    if (t.kind == TraitKind::InstantKill) {
        return t.args[0];
    }
    if (t.kind == TraitKind::ActivePoisonPhysical
        || t.kind == TraitKind::ActivePoisonSpecial
        || t.kind == TraitKind::PassivePoison) {
        return t.args[0] * 10;    
    }
    if (t.kind == TraitKind::Absorb) {
        return t.args[0] * 10;    
    }
    if (t.kind == TraitKind::ExtraDamagePhysical || t.kind == TraitKind::ExtraDamageSpecial) {
        return t.args[0] * 10;    
    }
    if (t.kind == TraitKind::PassiveStatDrop || t.kind == TraitKind::PassiveStatBoost) {
        return t.args[1] * 10;    
    }
    if (t.kind == TraitKind::Tenacious) {
        return trait_survive_prob_permille(t.args[0]);    
    }
    if (t.kind == TraitKind::Revival) {
        return trait_survive_prob_permille(t.args[1]);    
    }
    if (t.kind == TraitKind::VoidDodge) {
         
         
        return trait_survive_prob_permille(t.args[0]);
    }
    if (t.kind == TraitKind::CritImmunity) {
         
        if (t.args[0] <= 1) {
            return 62;    
        }
        return t.args[0] * 10;
    }
    return 0;
}

class BattleContext;

 
 
bool trait_proc_roll(const EffectiveTrait& t, BattleContext& ctx, int actor, int target);

 
 
struct TraitOverlay {
    EffectiveTrait trait;
    int source_owner = -1;     
    int source_slot = -1;      
    int source_valid_id = 0;   
};

 
 
struct TraitSuppression {
    TraitKind kind = TraitKind::None;
    int source_owner = -1;
    int source_slot = -1;
    int source_valid_id = 0;
};

 
 
 
 
 
 
 
 
struct TraitState {
    EffectiveTrait own;    
    std::vector<TraitOverlay> copies;
    std::vector<TraitSuppression> suppressions;

    void clear() {
        own = EffectiveTrait{};
        copies.clear();
        suppressions.clear();
    }
};

#endif  
