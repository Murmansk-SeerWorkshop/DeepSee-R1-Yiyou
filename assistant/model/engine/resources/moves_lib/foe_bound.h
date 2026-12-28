#pragma once
#include <fsm/battleContext.h>

 
 
namespace foe_bound {
inline void round(BattleContext* c, int self, State st, int id, int rounds, int start,
                  std::vector<int> ints, EffectFn fn) {
    const int foe = 1 - self;
    Effect e(id, 0, foe, rounds, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, st, foe, rounds, start);
    ce->source_id_ = id;
    c->register_skill_effect(st, foe, std::move(ce));
}

 
 
 
inline EffectResult arm(BattleContext* c, const EffectArgs& a) {
    const auto* v = a.int_args;
    const int self = v[0], foe = 1 - self, id = v[1], start = v[4];
    if (c->roundCount < start) return EffectResult::kOk;
    const auto kind = static_cast<SealKind>(v[2]);
    const int handle = c->rule_center_.grant_seal(self, -1, id, foe, kind, 1, 0, v[3],
        EffectScope::TEAM,
        [foe, stage = c->watcher_valid_id[foe], epoch = c->round_effect_valid_id[foe]]
        (BattleContext* b, int, int, bool) {
            return b->watcher_valid_id[foe] == stage && b->round_effect_valid_id[foe] == epoch;
        });
     
    const auto end = State::BATTLE_ROUND_END;
    Effect cleanup(id, 0, foe, 0, EffectArgs(std::vector<int>{handle}),
        [](BattleContext* b, const EffectArgs& p) {
            b->rule_center_.revoke(p.int_args[0]);
            return EffectResult::kOk;
        });
    auto node = std::make_unique<ContinuousEffect>(cleanup, end, foe, 1, c->roundCount);
    node->scope_ = EffectScope::TEAM;
    c->register_skill_effect(end, foe, std::move(node));
    return EffectResult::kOk;
}
inline void seal(BattleContext* c, int self, int id, SealKind kind, int rounds,
                 bool penetrable, int start) {
    if (rounds <= 0) return;
     
     
    if (kind == SealKind::SEAL_ATTACK && start > c->roundCount) {
        const int foe = 1 - self;
        for (const auto& [key, prior] : c->skills_effects.at(State::BATTLE_FIRST_BEFORE_SKILL_HIT, foe)) {
            if (prior->source_id_ != id || prior->getEffectId() != id ||
                prior->valid_id_ != c->round_effect_valid_id[foe] ||
                prior->getRegisteredRound() > c->roundCount || prior->isExpired(c->roundCount)) continue;
            rounds += start - c->roundCount;
            start = c->roundCount;
            break;
        }
    }
    const std::vector<int> args{self, id, static_cast<int>(kind), penetrable, start};
     
    if (kind == SealKind::SEAL_ATTACK) {
        for (State st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT})
            round(c, self, st, id, rounds, start, args, arm);
    } else {
        round(c, self, State::BATTLE_ROUND_START, id, rounds, start, args, arm);
        if (start == c->roundCount) arm(c, EffectArgs(args));
    }
}
inline void in_rounds(BattleContext* c, int self, int id, SealKind kind, int n, bool penetrable) {
    seal(c, self, id, kind, n, penetrable,
         c->currentState < State::BATTLE_FIRST_ACTION_START ? c->roundCount :
         c->round_effect_start_round(self, n));
}
 
 
inline void counted(BattleContext* c, int self, int id, SealKind kind, int n, bool penetrable) {
    const int foe = 1 - self;
    const int handle = c->rule_center_.grant_seal(self, -1, id, foe, kind, n, 0, penetrable,
        EffectScope::TEAM,
        [foe, stage = c->watcher_valid_id[foe], epoch = c->round_effect_valid_id[foe]]
        (BattleContext* b, int, int, bool) {
            return b->watcher_valid_id[foe] == stage && b->round_effect_valid_id[foe] == epoch;
        });
    for (auto type : {EventType::EVENT_BREAK, EventType::EVENT_ENTER_STAGE}) {
        auto& events = c->event_center_;
        for (const auto& [key, w] : events.watchers()) {
            if (w.owner == foe && w.source_effect_id == id && w.type == type) {
                events.remove_watcher(key);
                break;
            }
        }
        events.register_watcher(type, foe, c->roundCount, 0, false,
            [foe, handle, type, stage = c->watcher_valid_id[foe], epoch = c->round_effect_valid_id[foe]]
            (BattleContext* b, const BattleEvent& ev) {
                 
                if ((type == EventType::EVENT_BREAK ? ev.target : ev.actor) == foe &&
                    (b->round_effect_valid_id[foe] != epoch || b->watcher_valid_id[foe] != stage))
                    b->rule_center_.revoke(handle);
            }, WatcherScope::TEAM, 0, id, BattleCallbackCopy::Audited);
    }
}
}  
