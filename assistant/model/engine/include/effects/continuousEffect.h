#ifndef CONTINUOUS_EFFECT_H
#define CONTINUOUS_EFFECT_H

#include <memory>
#include <functional>
#include <effects/effect.h>

class BattleContext;
class Skills;
enum class State;

 











 
enum class EffectKind {
    GENERIC,     
    ROUND,       
};

 
enum class EffectScope {
    ON_STAGE,
    TEAM,
};

 
 
 
 
 
 
 
enum class EffectWindowKind {
    InRounds,
    NextRounds,
};

class ContinuousEffect {
public:
     
     
     
     
     
    ContinuousEffect(Effect e, State trigger, int owner, int duration, int registeredRound)
        : owner_(owner)
        , effect_(std::move(e))
        , trigger_state_(trigger)
        , registered_round_(registeredRound)
        , duration_rounds_(duration) {}

    virtual ~ContinuousEffect() = default;

     
     
    virtual bool operator()(BattleContext* ctx) {
        if (!effect_.logic) {
            return false;
        }
        effect_.logic(ctx, effect_.args);
        return true;
    }
    virtual bool check(BattleContext* ctx) const { (void)ctx; return false; }
    virtual bool consume(BattleContext* ctx) { (void)ctx; return false; }
    State getTriggerState() const { return trigger_state_; }
    int owner() const { return owner_; }
    virtual bool isExpired(int currentRound) const {
        if (duration_rounds_ < 0) {
            return false;   
        }
        return currentRound - registered_round_ >= duration_rounds_;
    }
    int getEffectId() const { return effect_.logic ? effect_.id : -1; }
    bool isRoundEffect() const { return duration_rounds_ > 0; }
     
     
     
     
     
     
    bool isActionOneShot() const { return duration_rounds_ == 1 && effect_.left_round == 0; }
    int getEffectCategory() const { return effect_.logic ? effect_.id : -1; }
    Effect* getEffect() { return &effect_; }
    const Effect* getEffect() const { return &effect_; }
    int getRegisteredRound() const { return registered_round_; }
     
     
    int getDurationRounds() const { return duration_rounds_; }

     
     
    void force_expire(int currentRound) {
        if (duration_rounds_ > 0) {
            registered_round_ = currentRound - duration_rounds_;
        }
    }

     
     
     
     
    int valid_id_ = 0;

     
    int source_id_ = 0;
    int soul_host_slot_ = -1;  
     
    EffectScope scope_ = EffectScope::ON_STAGE;
     
    bool once_ = false;
     
    bool counted_ = false;
     
    EffectKind kind_ = EffectKind::GENERIC;

protected:
    int owner_;
    Effect effect_;                     
    State trigger_state_{};             
    int registered_round_ = -1;         
    int duration_rounds_ = -1;          
};

#endif  
