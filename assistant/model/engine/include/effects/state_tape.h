#ifndef STATE_TAPE_H
#define STATE_TAPE_H

 
 
 
 
 
 
 
 
 
 

#include <cstdint>
#include <string>
#include <vector>

#include <effects/event_center.h>
#include <fsm/state.h>

 
constexpr int kSampleLevelSlots = 6;

 
struct StateSample {
    int seq = 0;     
    int state = 0;   
    int round = 0;
    int actor = -1;   

     
    int hp[2] = {0, 0};
    int max_hp[2] = {0, 0};

     
     
     
    int pet_id[2] = {-1, -1};
    std::string pet_name[2];
    int pet_slot[2] = {-1, -1};

     
     
    int levels[2][kSampleLevelSlots] = {};

     
    int pending_damage = 0;
    int resolved_damage = 0;

     
    std::vector<BattleEvent> events;

    bool operator==(const StateSample&) const = default;
};

 
class StateTape {
public:
    bool enabled() const { return enabled_; }
    void set_enabled(bool on) {
        enabled_ = on;
        if (!on) {
            samples_.clear();
            current_events_.clear();
        }
    }

    const std::vector<StateSample>& samples() const { return samples_; }
    int next_seq() const { return next_seq_; }

     
     
    void clear_delivered() { samples_.clear(); }

     
    std::vector<BattleEvent>* event_sink() { return enabled_ ? &current_events_ : nullptr; }
    const std::vector<BattleEvent>* event_sink() const { return enabled_ ? &current_events_ : nullptr; }

     
     
    void record(int state, int round, int actor, const int hp[2], const int max_hp[2],
                const int levels[2][kSampleLevelSlots], int pending_damage, int resolved_damage,
                const int pet_id[2] = nullptr, const std::string* pet_name = nullptr,
                const int pet_slot[2] = nullptr) {
        if (!enabled_) {
            current_events_.clear();
            return;
        }
        StateSample s;
        s.seq = ++next_seq_;
        s.state = state;
        s.round = round;
        s.actor = actor;
        for (int i = 0; i < 2; ++i) {
            s.hp[i] = hp[i];
            s.max_hp[i] = max_hp[i];
            if (pet_id) {
                s.pet_id[i] = pet_id[i];
                s.pet_name[i] = pet_name[i];
                if (pet_slot) {
                    s.pet_slot[i] = pet_slot[i];
                }
            }
            for (int k = 0; k < kSampleLevelSlots; ++k) {
                s.levels[i][k] = levels[i][k];
            }
        }
        s.pending_damage = pending_damage;
        s.resolved_damage = resolved_damage;
        s.events = std::move(current_events_);
        current_events_.clear();
        samples_.push_back(std::move(s));
    }

     
    static constexpr std::size_t kMaxBufferedSamples = 4096;

    bool overflowed() const { return samples_.size() >= kMaxBufferedSamples; }

private:
    bool enabled_ = false;
    int next_seq_ = 0;
    std::vector<StateSample> samples_;
    std::vector<BattleEvent> current_events_;
};

#endif   
