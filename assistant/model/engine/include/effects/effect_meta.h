#ifndef EFFECT_META_H
#define EFFECT_META_H

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <effects/continuousEffect.h>   
#include <effects/effect.h>

 
 
 
 
 
 
 
 
 
 
 
 

enum class EffectCategory {
    Unknown,        
    StatusInflict,  
    StatChange,     
    DamageModify,   
    Heal,           
    Priority,       
    Shield,         
    Drain,          
    Penetration,    
    Combo,          
    Other,          
};

 
struct EffectChance {
    int value = -1;       
    int arg_index = -1;   

    bool present() const { return value >= 0 || arg_index >= 0; }
     
    int resolve(const EffectArgs& args) const {
        if (arg_index >= 0 && args.int_args && arg_index < args.int_count) {
            return args.int_args[arg_index];
        }
        return value;
    }
};

 
enum class EffectClass {
    Undefined,   
    Inherent,    
    Hit,         
};

 
 
struct NullifyPolicy {
    bool hit_effect_invalidatable = true;   
    bool invalid_compensatable = true;      
};

struct EffectMeta {
    EffectCategory category = EffectCategory::Unknown;
    EffectChance chance;
    EffectClass cls = EffectClass::Undefined;
    NullifyPolicy nullify;
     
     
    EffectWindowKind window = EffectWindowKind::InRounds;
    std::string source_note;   
};

 
 
class EffectMetaCatalog {
public:
    static EffectMetaCatalog& instance();

     
    bool build();
    bool ready() const { return built_; }

     
    const EffectMeta* find(int effect_id) const;

     
     
     
    bool is_status_inflict_at_most(int effect_id, const EffectArgs& args, int threshold_pct) const;

private:
    EffectMetaCatalog() = default;

    bool built_ = false;
    std::unordered_map<int, EffectMeta> metas_;
};

#endif  