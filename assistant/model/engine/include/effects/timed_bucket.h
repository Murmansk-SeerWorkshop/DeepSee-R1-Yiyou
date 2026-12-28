#ifndef TIMED_BUCKET_H
#define TIMED_BUCKET_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include <effects/continuousEffect.h>
#include <fsm/state.h>

class BattleContext;

 
using TimedEffectMap = std::map<uint64_t, std::unique_ptr<ContinuousEffect>>;
 
using TimedBucketMap = std::unordered_map<State, std::array<TimedEffectMap, 2>>;

 
 
inline uint64_t timed_effect_key(const ContinuousEffect& effect) {
    const int eid = effect.getEffectId();
    const uint64_t lo = static_cast<uint32_t>(eid > 0 ? eid : 0);
    return (static_cast<uint64_t>(effect.source_id_) << 32) | lo;
}

class TimedBucket {
public:
     
     
     
     
     
     
     
     
    inline void register_effect(State trigger, int owner,
                                std::unique_ptr<ContinuousEffect> effect,
                                int epoch_valid_id) {
        if (!effect || owner < 0 || owner > 1) {
            return;
        }
        TimedEffectMap& effects = buckets_[trigger][owner];
        uint64_t key;
        if (effect->source_id_ > 0) {
            key = timed_effect_key(*effect);
        } else {
             
             
            while (next_anonymous_key_ <= UINT32_MAX && effects.count(next_anonymous_key_)) {
                ++next_anonymous_key_;
            }
            if (next_anonymous_key_ > UINT32_MAX) {
                throw std::overflow_error("timed bucket anonymous key space exhausted");
            }
            key = next_anonymous_key_++;
        }
        effect->counted_ = effect->isRoundEffect() && !effect->isActionOneShot();
        if (effect->counted_) {
            ++active_round_count_[owner];
        }
        effect->valid_id_ = epoch_valid_id;
        auto it = effects.find(key);
        if (it != effects.end() && it->second->counted_) {
            --active_round_count_[owner];
            if (active_round_count_[owner] < 0) {
                active_round_count_[owner] = 0;
            }
        }
        effects[key] = std::move(effect);
    }

     
     
     
     
     
    void execute_at(State state, int owner, BattleContext* ctx);

     
     
    void cleanup(int current_round, const int (&epoch_valid_id)[2]);

     
     
     
     
    inline void break_round_effects(int owner, int current_round) {
        if (owner < 0 || owner > 1) {
            return;
        }
         
         
         
        for (auto& [state, per_player] : buckets_) {
            (void)state;
            for (auto& [key, effect] : per_player[owner]) {
                (void)key;
                if (effect->isRoundEffect() && !effect->isActionOneShot()
                    && !effect->isExpired(current_round)) {
                    effect->force_expire(current_round);
                }
            }
        }
    }

     
     
     
    inline void refresh_permanent_epoch(int owner, int epoch) {
        if (owner < 0 || owner > 1) {
            return;
        }
        for (auto& [state, per_player] : buckets_) {
            (void)state;
            for (auto& [key, effect] : per_player[owner]) {
                (void)key;
                if (!effect->isRoundEffect()) {
                    effect->valid_id_ = epoch;
                }
            }
        }
    }

     
    void reset_round_count(int owner) {
        if (owner >= 0 && owner <= 1) {
            active_round_count_[owner] = 0;
            for (auto& [state, per_player] : buckets_) {
                (void)state;
                for (auto& [key, effect] : per_player[owner]) {
                    (void)key;
                    effect->counted_ = false;
                }
            }
        }
    }

    void clear() {
        buckets_.clear();
        active_round_count_[0] = 0;
        active_round_count_[1] = 0;
    }

    int active_round_count(int owner) const {
        return (owner >= 0 && owner <= 1) ? active_round_count_[owner] : 0;
    }

    bool empty_at(State state, int owner) const;

     
     
    TimedEffectMap& at(State trigger, int owner) { return buckets_[trigger][owner]; }
    const TimedEffectMap& at(State trigger, int owner) const;

     
    const TimedBucketMap& all() const { return buckets_; }

private:
    friend class BattleClone;
    TimedBucketMap buckets_;
    uint64_t next_anonymous_key_ = 1;
     
     
    int active_round_count_[2] = {0, 0};
};

#endif   
