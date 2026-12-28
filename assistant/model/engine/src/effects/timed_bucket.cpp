#include <effects/timed_bucket.h>
#include <effects/duel_defeat.h>

#include <fsm/battleContext.h>

#include <vector>

namespace {

 
 
inline bool is_epoch_invalidated(const ContinuousEffect& effect, int epoch_valid_id) {
    return effect.scope_ == EffectScope::ON_STAGE && effect.valid_id_ != epoch_valid_id;
}

}   

void TimedBucket::execute_at(State state, int owner, BattleContext* ctx) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
     
     
     
     
    const auto drains = [](int id) { return id == 717 || id == 1303 || id == 2093; };
    const bool drain_before_damage = this == &ctx->skills_effects &&
        ctx->ws.skill_resolution_flags[owner].allowAttackDamagePipeline;
    if (drain_before_damage &&
        (state == State::BATTLE_FIRST_ATTACK_DAMAGE || state == State::BATTLE_SECOND_ATTACK_DAMAGE)) {
        const State after = state == State::BATTLE_FIRST_ATTACK_DAMAGE
            ? State::BATTLE_FIRST_AFTER_ACTION : State::BATTLE_SECOND_AFTER_ACTION;
        if (auto pos = buckets_.find(after); pos != buckets_.end()) {
            for (auto& [key, e] : pos->second[owner]) {
                if (drains(e->getEffectId()) && e->isRoundEffect() && !e->isActionOneShot() &&
                    !is_epoch_invalidated(*e, ctx->round_effect_valid_id[owner]) &&
                    !e->isExpired(ctx->roundCount)) {
                    EventCenter::Source source(ctx->event_center_, e->getEffectId());
                    (*e)(ctx);
                }
            }
        }
    }
    auto state_it = buckets_.find(state);
    if (state_it == buckets_.end()) {
        return;
    }

    TimedEffectMap& effects = state_it->second[owner];
    std::vector<uint64_t> once_keys;   
    for (auto& [key, effect] : effects) {
        if (drain_before_damage && drains(effect->getEffectId()) && effect->isRoundEffect() &&
            !effect->isActionOneShot() &&
            (state == State::BATTLE_FIRST_AFTER_ACTION || state == State::BATTLE_SECOND_AFTER_ACTION)) {
            continue;
        }
        if (is_epoch_invalidated(*effect, ctx->round_effect_valid_id[owner])) {
            continue;   
        }
        if (!effect->isExpired(ctx->roundCount)) {
             
            struct RestoreSlot {
                int& slot;
                int saved;
                ~RestoreSlot() { slot = saved; }
            } restore{ctx->active_soul_slot[owner], ctx->active_soul_slot[owner]};
            ctx->active_soul_slot[owner] = effect->soul_host_slot_;
            const bool after = state == State::BATTLE_FIRST_AFTER_ACTION ||
                               state == State::BATTLE_SECOND_AFTER_ACTION ||
                               state == State::BATTLE_FIRST_ACTION_END ||
                               state == State::BATTLE_SECOND_ACTION_END;
            if (!(after && this == &ctx->skills_effects && ctx->getPet(1-owner).hp <= 0 &&
                  duel_defeat::suppress_lost_duel_reward(ctx, owner, effect->source_id_))) {
                const bool counted = state == State::BATTLE_ROUND_START && effect->isRoundEffect() &&
                                     effect->scope_ == EffectScope::ON_STAGE;
                if (counted) ctx->ws.count_round_slots(owner, -1);
                 
                const int id = this == &ctx->soul_mark_effects && effect->source_id_ > 0
                             ? effect->source_id_ : effect->getEffectId();
                EventCenter::Source source(ctx->event_center_, id);
                (*effect)(ctx);
                if (counted) ctx->ws.count_round_slots(owner, 1);
            }
            if (effect->once_) {
                once_keys.push_back(key);
            }
        }
    }
     
    for (uint64_t key : once_keys) {
        auto it = effects.find(key);
        if (it == effects.end()) continue;
         
        if (it->second->counted_ && active_round_count_[owner] > 0) {
            --active_round_count_[owner];
        }
        effects.erase(it);
    }
}

void TimedBucket::cleanup(int current_round, const int (&epoch_valid_id)[2]) {
    for (auto& [state, per_player] : buckets_) {
        (void)state;
        for (int p = 0; p < 2; ++p) {
            TimedEffectMap& effects = per_player[p];
            if (effects.empty()) {
                continue;
            }

             
             
            int removed_round = 0;
            for (const auto& [key, effect] : effects) {
                (void)key;
                if (!effect->counted_) {
                    continue;   
                }
                if (effect->isExpired(current_round)
                    || is_epoch_invalidated(*effect, epoch_valid_id[p])) {
                    ++removed_round;
                }
            }

             
             
             
            std::erase_if(effects, [&](const auto& kv) {
                const ContinuousEffect& effect = *kv.second;
                 
                 
                if (effect.isRoundEffect() || effect.isActionOneShot()) {
                    return effect.isExpired(current_round)
                        || is_epoch_invalidated(effect, epoch_valid_id[p]);
                }
                return is_epoch_invalidated(effect, epoch_valid_id[p]);
            });

            active_round_count_[p] -= removed_round;
            if (active_round_count_[p] < 0) {
                active_round_count_[p] = 0;
            }
        }
    }
}

bool TimedBucket::empty_at(State state, int owner) const {
    if (owner < 0 || owner > 1) {
        return true;
    }
    auto it = buckets_.find(state);
    if (it == buckets_.end()) {
        return true;
    }
    return it->second[owner].empty();
}

const TimedEffectMap& TimedBucket::at(State trigger, int owner) const {
    static const TimedEffectMap kEmpty;
    if (owner < 0 || owner > 1) {
        return kEmpty;
    }
    auto it = buckets_.find(trigger);
    if (it == buckets_.end()) {
        return kEmpty;
    }
    return it->second[owner];
}
