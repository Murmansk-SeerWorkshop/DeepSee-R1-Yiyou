#ifndef PINK_DAMAGE_PIPELINE_H
#define PINK_DAMAGE_PIPELINE_H

#include <effects/battle_callback_copy.h>
#include <algorithm>
#include <array>
#include <functional>
#include <vector>

class BattleContext;

 


















 










enum class PinkDamageTier {
    FIXED,     
    PERCENT,   
};

struct PinkDamageResolved {
    int target = -1;
    int actor = -1;
    PinkDamageTier tier = PinkDamageTier::FIXED;
    int raw = 0;
    int final = 0;
    int absorbed = 0;
     
     
     
     
     
     
    int true_damage = 0;
     
    bool to_hood = false;
     
     
     
     
     
};

 
























































enum class PinkDamagePhase {
    RESIST,         
    IMMUNE,         
    REDUCE_EXTRA,   
    AMP,            
    PINK_TO_HOOD,   
    PINK_TO_TRUE_IMMUNE,     
    CAP,            
    HOOD,           
    PINK_TO_TRUE_UNHARMED,   
    FINAL,          
};

 




















class PinkDamagePipeline {
public:
    static constexpr int kPhaseCount = 10;

    PinkDamagePipeline() = default;
    PinkDamagePipeline(const PinkDamagePipeline&) = delete;
    PinkDamagePipeline& operator=(const PinkDamagePipeline&) = delete;

     
     
     
    void register_effect(PinkDamagePhase phase, int owner,
                         std::function<void(BattleContext*, int)> fn,
                         int valid_id = 0, bool team = false,
                         BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        if (owner < 0 || owner > 1) {
            return;
        }
        auto& bucket = buckets_[static_cast<int>(phase)][owner];
        bucket.erase(std::remove_if(bucket.begin(), bucket.end(),
                                    [&](const PinkDamageEffect& e) {
                                        return !e.team && e.valid_id != valid_id;
                                    }),
                     bucket.end());
        bucket.push_back(PinkDamageEffect{std::move(fn), valid_id, team,
                                          copy == BattleCallbackCopy::Audited});
    }

    bool clone_into(PinkDamagePipeline& destination) const {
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

     



    void run(BattleContext* ctx, int actor, int target);

    void clear() {
        for (auto& owner_buckets : buckets_) {
            for (auto& bucket : owner_buckets) {
                bucket.clear();
            }
        }
    }

     
    static constexpr PinkDamagePhase kOrder[kPhaseCount] = {
        PinkDamagePhase::RESIST,         
        PinkDamagePhase::IMMUNE,         
        PinkDamagePhase::REDUCE_EXTRA,   
        PinkDamagePhase::AMP,            
        PinkDamagePhase::PINK_TO_HOOD,           
        PinkDamagePhase::PINK_TO_TRUE_IMMUNE,    
        PinkDamagePhase::CAP,                    
        PinkDamagePhase::HOOD,                   
        PinkDamagePhase::PINK_TO_TRUE_UNHARMED,  
        PinkDamagePhase::FINAL,                  
    };

private:
    struct PinkDamageEffect {
        std::function<void(BattleContext*, int)> fn;
        int valid_id = 0;
        bool team = false;
        bool clone_copyable = false;
    };
     
    std::array<std::array<std::vector<PinkDamageEffect>, 2>, kPhaseCount> buckets_{};
};

#endif  
