#ifndef EVENT_CENTER_H
#define EVENT_CENTER_H

#include <algorithm>
#include <deque>
#include <functional>
#include <iostream>
#include <string>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include <effects/battle_callback_copy.h>

class BattleContext;

 





enum class EventType {
    EVENT_BREAK,              
    EVENT_DEATH,              
    EVENT_CONTROLLED,         
    EVENT_ANOMALY_APPLIED,    
    EVENT_HIT,                
    EVENT_TAKE_DAMAGE,        
    EVENT_SHIELD_BROKEN,      
    EVENT_ENTER_STAGE,        
    EVENT_SWAP,               
     
     
     
     
     
     
     
     
     
    EVENT_OPPONENT_DEFEATED,
    EVENT_SKILL_INVALID,      
     
    EVENT_SKILL_USED,         
                              
                              
    EVENT_STAT_BOOSTS_LOST,   
                              
                              
    EVENT_ATTACK_BLOCKED,     
     
     
     
     
     
     
     
     
    EVENT_SKILL_ARMOR_RESOLVED,
     
     
     
     
     
    EVENT_TAKE_PINK_DAMAGE,
     
     
     
     
     
     
    EVENT_HP_EXHAUSTED,
     
     
     
    EVENT_HP_TO_ZERO,
     
     
     
     
    EVENT_VANISH,
     
     
     
     
     
     
     
     
     
     
     
    EVENT_STAT_CHANGED,
     
     
     
     
     
     
    EVENT_ANOMALY_EXPIRED,
     
     
     
     
     
     
     
    EVENT_ANOMALY_RESISTED,
     
     
     
     
     
     
     
    EVENT_ANOMALY_IMMUNED,
     
     
     
     
     
     
     
    EVENT_PP_REDUCED,
     
     
     
     
     
     
     
     
     
     
     
    EVENT_BEFORE_SKILL_HIT,
     
     
     
     
     
     
     
     
    EVENT_HEAL_RESTORED,
     
     
     
     
     
     
     
    EVENT_STAT_REMOVED,

     
     
     
     
     
     
     
    EVENT_ANOMALY_CONVERTED,
     
     
     
     
     
     
    EVENT_DAMAGE_IMMUNED,

     
     
     
     
     
     
     
     
     
     
    EVENT_ANOMALY_ATTACH_LOW_CHANCE,
     
     
     
     
     
     
     
     
     
    EVENT_LETHAL_DAMAGE_TAKEN,
     
    EVENT_HEAL_BLOCKED,
     
    EVENT_REMOVAL_IMMUNED,
    EVENT_ANOMALY_ATTACH_MID_CHANCE,  
     
    EVENT_HEAL_AT_FULL,
     
     
     
     
    EVENT_ATTACK_RESOLVED,
    EVENT_LETHAL_DAMAGE_IMMUNED,  
    EVENT_RESISTANCE_TRIGGERED,  
    EVENT_TRAIT_ATTEMPT,  
    EVENT_ANOMALY_ATTEMPT,  
};

 






struct BattleEvent {
    EventType type;
    int actor = -1;
    int target = -1;
    int amount = 0;
     
     
     
     
     
    int state = kNoEventState;
     
     
    int grant_id = -1;
     
    bool blocked = false;
     
     
     
    int slot = -1;
     
     
     
     
     
     
    int damage_kind = -1;
     
     
    int cause = 0;
     
    int stat_index = -1;    
    int level_after = 0;    
    int level_delta = 0;    
     
     
    bool used_attribute = false;
     
    int stat_loss_kind = -1;
     
     
    int converted_to = -1;
     
     
     
    int skill_id = -1;
    std::string skill_name;
     
     
     
     
    int chance_source = -1;
     
     
     
     
     
     
     
    int switch_cause = -1;
     
    bool lethal_damage = false;
    static constexpr int kNoEventState = -999;

    bool operator==(const BattleEvent&) const = default;
};

 











 
enum class WatcherScope {
    ON_STAGE,   
    TEAM,       
};

struct EventWatcher {
    EventType type;
    int owner;                                     
    int register_round;
    int duration_rounds;                           
    bool once;
    WatcherScope scope_ = WatcherScope::ON_STAGE;
    int valid_id_ = 0;    
    int source_effect_id = 0;    
    std::function<void(BattleContext*, const BattleEvent&)> fn;
    bool clone_copyable = false;
};

 









class EventCenter {
public:
    struct Limit : std::runtime_error { using std::runtime_error::runtime_error; };

    unsigned action_events() const { return emitted_; }
    void begin_action(unsigned limit) {
        emitted_ = 0;
        limit_ = limit;
        source_ = last_source_ = 0;
    }

     
    class Source {
        EventCenter& center_;
        int saved_;
    public:
        Source(EventCenter& center, int id) : center_(center), saved_(center.source_) {
            if (id > 0) center_.source_ = id;
        }
        ~Source() { center_.source_ = saved_; }
    };

    EventCenter() = default;
    EventCenter(const EventCenter&) = delete;
    EventCenter& operator=(const EventCenter&) = delete;

     








    int register_watcher(EventType type, int owner, int register_round, int duration_rounds,
                         bool once, std::function<void(BattleContext*, const BattleEvent&)> fn,
                         WatcherScope scope = WatcherScope::ON_STAGE,
                         int valid_id = 0, int source_effect_id = 0,
                         BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
        const int id = next_id_++;
        watchers_.emplace(id, EventWatcher{type, owner, register_round, duration_rounds,
                                           once, scope, valid_id, source_effect_id,
                                           std::move(fn), copy == BattleCallbackCopy::Audited});
        by_type_[type].push_back(id);
        return id;
    }

    void remove_watcher(int watcher_id) {
        auto it = watchers_.find(watcher_id);
        if (it == watchers_.end()) {
            return;
        }
        const EventType type = it->second.type;
        watchers_.erase(it);
        auto bit = by_type_.find(type);
        if (bit == by_type_.end()) {
            return;
        }
        auto& ids = bit->second;
        ids.erase(std::remove(ids.begin(), ids.end(), watcher_id), ids.end());
        if (ids.empty()) {
            by_type_.erase(bit);
        }
    }

     



    void emit(const BattleEvent& event) {
        last_source_ = source_;
        if (++emitted_ > limit_ && limit_) fail("count");
        pending_.push_back(event);
    }

     






    void set_delivery_sink(std::vector<BattleEvent>* sink) { sink_ = sink; }

     




    void drain(BattleContext* ctx, int current_round) {
        drain(ctx, current_round, nullptr);
    }
     
    void drain(BattleContext* ctx, int current_round, const int* watcher_valid_id) {
        if (pending_.empty()) {
            return;
        }
        struct DrainScope {
            int& depth;
            ~DrainScope() { --depth; }
        } scope{draining_};
        ++draining_;
         
         
         
        constexpr int kMirrorWaves = 1 + 2 * 10;
        constexpr int kLongestReplay = 26;
        constexpr int kMaxWaves = std::max(kMirrorWaves, kLongestReplay);
        if (draining_ > kMaxWaves) fail("depth");
        int waves = 0;
        while (!pending_.empty() && waves++ < kMaxWaves) {
             
            std::deque<BattleEvent> wave = std::move(pending_);
            pending_.clear();
            for (const BattleEvent& event : wave) {
                if (sink_ != nullptr && event.type != EventType::EVENT_ANOMALY_ATTEMPT) {
                    sink_->push_back(event);
                }
                deliver(ctx, current_round, event, watcher_valid_id);
            }
        }
        if (!pending_.empty()) fail("waves");
    }

     



    void cleanup(int current_round, const int* watcher_valid_id = nullptr) {
        for (auto it = watchers_.begin(); it != watchers_.end();) {
            const EventWatcher& watcher = it->second;
            const bool window_expired = watcher.duration_rounds > 0
                && current_round - watcher.register_round >= watcher.duration_rounds;
            const bool switch_invalidated = (watcher_valid_id != nullptr)
                && watcher.scope_ == WatcherScope::ON_STAGE
                && watcher.valid_id_ != watcher_valid_id[watcher.owner];
            if (window_expired || switch_invalidated) {
                const int id = it->first;
                const EventType type = watcher.type;
                it = watchers_.erase(it);
                auto bit = by_type_.find(type);
                if (bit == by_type_.end()) {
                    continue;
                }
                auto& ids = bit->second;
                ids.erase(std::remove(ids.begin(), ids.end(), id), ids.end());
                if (ids.empty()) {
                    by_type_.erase(bit);
                }
            } else {
                ++it;
            }
        }
    }

    void clear_all() {
        watchers_.clear();
        by_type_.clear();
        pending_.clear();
    }

     
     
     
    bool defeat_effects_suppressed[2]{};

    int watch_count(EventType type) const {
        auto it = by_type_.find(type);
        return it == by_type_.end() ? 0 : static_cast<int>(it->second.size());
    }

    bool has_watchers(EventType type) const {
        return watch_count(type) > 0;
    }

     
     
     
     
     
    const std::unordered_map<int, EventWatcher>& watchers() const { return watchers_; }
    bool quiescent() const noexcept { return !draining_ && pending_.empty(); }

private:
    friend class BattleClone;
     
    static unsigned blocked_defeat_sides(BattleContext*, const BattleEvent&);
     
     
    void deliver(BattleContext* ctx, int current_round, const BattleEvent& event,
                 const int* watcher_valid_id) {
        auto it = by_type_.find(event.type);
        if (it == by_type_.end()) {
            return;
        }
        const unsigned blocked = (event.type == EventType::EVENT_DEATH ||
                                  event.type == EventType::EVENT_OPPONENT_DEFEATED)
                                 ? blocked_defeat_sides(ctx, event) : 0;
         
        const std::vector<int> ids = it->second;
        for (int wid : ids) {
            auto eit = watchers_.find(wid);
            if (eit == watchers_.end()) {
                continue;
            }
            EventWatcher& watcher = eit->second;
            if (blocked && watcher.owner >= 0 && watcher.owner < 2 && (blocked & (1u << watcher.owner)))
                continue;
            if (watcher.duration_rounds > 0
                && current_round - watcher.register_round >= watcher.duration_rounds) {
                continue;   
            }
             
            if (watcher.scope_ == WatcherScope::ON_STAGE
                && watcher_valid_id != nullptr
                && watcher.valid_id_ != watcher_valid_id[watcher.owner]) {
                continue;
            }
             
             
             
             
             
             
            if (event.type == EventType::EVENT_DEATH
                && event.target >= 0 && event.target <= 1
                && defeat_effects_suppressed[event.target]
                && watcher.owner == event.target) {
                continue;
            }
             
             
             
            const bool once = watcher.once;
             
             
             
             
             
            std::function<void(BattleContext*, const BattleEvent&)> fn = watcher.fn;
            if (fn) {
                Source source(*this, watcher.source_effect_id);
                fn(ctx, event);
            }
            if (once) {
                remove_watcher(wid);
            }
        }
    }

    std::unordered_map<int, EventWatcher> watchers_;           
    std::unordered_map<EventType, std::vector<int>> by_type_;  
    std::deque<BattleEvent> pending_;                          
    std::vector<BattleEvent>* sink_ = nullptr;                 
    unsigned emitted_ = 0, limit_ = 0;
    int draining_ = 0, source_ = 0, last_source_ = 0;
    [[noreturn]] void fail(const char* reason) const {
        throw Limit(std::string("EVENT_LIMIT ") + reason +
                    " events=" + std::to_string(emitted_) +
                    " effect=" + std::to_string(last_source_));
    }
    int next_id_ = 1;
};

#endif  
