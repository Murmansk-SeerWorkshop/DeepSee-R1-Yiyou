#pragma once
#include <fsm/battleContext.h>

 
namespace hardness_bypass {
constexpr int key = 990210830;

inline void grant(BattleContext* c, int attacker) {
    c->getPet(attacker).on_stage_storage[key] = c->skill_use_seq[attacker];
}

inline bool active(BattleContext* c, int attacker) {
    if (attacker < 0 || attacker > 1) return false;
    const auto& state = c->getPet(attacker).on_stage_storage;
    const auto it = state.find(key);
    if (it == state.end()) return false;
    const int* seq = std::any_cast<int>(&it->second);
    return seq && *seq == c->skill_use_seq[attacker];
}
}
