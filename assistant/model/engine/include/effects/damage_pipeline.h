#ifndef DAMAGE_PIPELINE_H
#define DAMAGE_PIPELINE_H

#include <effects/battle_callback_copy.h>
#include <cstdint>
#include <algorithm>
#include <array>
#include <functional>
#include <vector>

class BattleContext;

 
































enum class DamagePhase {
    GUARD_DETECT,   
    AMP,            
    AMP_EXTRA,      
    REDUCE_TRAIT,   
    REDUCE_FLAT,    
    REDUCE_PCT,     
    FLOOR,          
    CAP,            
    BLOCK,          
    DETECT,         
    FINAL_CORRECT,  
    REDUCE_END,     
    AMP_TRAIT,      
    LEGACY_REDUCE,  
    EXTRA_REDUCE,   
    LATE_AMP,       
    COUNTER_REWRITE,  
};

 











enum class DamageEffectCategory {
    AMP,       
    MITIGATE,  
    BLOCK,     
    DETECT,    
};

struct DamageEffect {
    DamageEffectCategory category;
    std::function<void(BattleContext*, int owner)> fn;   
     
     
     
     
     
     
     
     
     
     
     
     
    int valid_id = 0;
    bool team = false;
    bool clone_copyable = false;
};

 










class DamagePipeline {
public:
    static constexpr int kPhaseCount = static_cast<int>(DamagePhase::COUNTER_REWRITE) + 1;

    DamagePipeline() = default;
    DamagePipeline(const DamagePipeline&) = delete;
    DamagePipeline& operator=(const DamagePipeline&) = delete;

    void register_effect(DamagePhase phase, int owner, DamageEffectCategory category,
                         std::function<void(BattleContext*, int)> fn,
                         int valid_id = 0, bool team = false,
                         BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        if (owner < 0 || owner > 1) {
            return;
        }
        auto& bucket = buckets_[static_cast<int>(phase)][owner];
         
        bucket.erase(std::remove_if(bucket.begin(), bucket.end(),
                                    [&](const DamageEffect& e) {
                                        return !e.team && e.valid_id != valid_id;
                                    }),
                     bucket.end());
        bucket.push_back(DamageEffect{category, std::move(fn), valid_id, team,
                                      copy == BattleCallbackCopy::Audited});
    }

    bool clone_into(DamagePipeline& destination) const {
        for (const auto& phase : buckets_) {
            for (const auto& side : phase) {
                for (const auto& effect : side) {
                    if (!effect.clone_copyable) return false;
                }
            }
        }
        auto copy = buckets_;
        destination.buckets_.swap(copy);
        return true;
    }

     








    void run(BattleContext* ctx, int attacker, int defender,
             uint32_t phase_mask = kAllPhases);

     
    static constexpr uint32_t kAllPhases = 0xFFFFFFFFu;
     
    static constexpr uint32_t phase_bit(DamagePhase phase) {
        return 1u << static_cast<int>(phase);
    }

    void clear() {
        for (auto& owner_buckets : buckets_) {
            for (auto& bucket : owner_buckets) {
                bucket.clear();
            }
        }
    }

     
    static constexpr DamagePhase kOrder[kPhaseCount] = {
        DamagePhase::REDUCE_TRAIT,    
        DamagePhase::GUARD_DETECT,    
        DamagePhase::AMP_TRAIT,       
        DamagePhase::AMP,             
        DamagePhase::AMP_EXTRA,       
        DamagePhase::FLOOR,           
        DamagePhase::LEGACY_REDUCE,  
        DamagePhase::REDUCE_FLAT,     
        DamagePhase::REDUCE_PCT,      
        DamagePhase::EXTRA_REDUCE,   
        DamagePhase::LATE_AMP,       
        DamagePhase::REDUCE_END,      
        DamagePhase::CAP,             
        DamagePhase::COUNTER_REWRITE,
        DamagePhase::BLOCK,           
        DamagePhase::DETECT,          
        DamagePhase::FINAL_CORRECT,   
    };

private:
     
    std::array<std::array<std::vector<DamageEffect>, 2>, kPhaseCount> buckets_{};
};

#endif  
