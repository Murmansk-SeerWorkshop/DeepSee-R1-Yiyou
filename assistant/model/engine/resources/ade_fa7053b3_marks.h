#pragma once
 
namespace five {
enum Kind { Metal, Wood, Water, Rock };
inline bool host(BattleContext *c, int s) { return c->find_mark_in_roster(s, 2533) >= 0; }    
inline auto &ledger(BattleContext *c, int s) { return c->seerRobot[s].elfPets[0].soulmark_storage; }
inline int left(BattleContext *c, int s, int k) {
    auto &m = ledger(c, s);
    auto it = m.find(253310 + k);
    return it == m.end() ? 0 : std::max(0, any_int_or(it->second) - c->roundCount);
}
inline int total(BattleContext *c, bool turns = false) {
    int n = 0;
    for (int k = 0; k < 4; k++) {
        int a = left(c, 0, k), b = left(c, 1, k);
        n += turns ? a + b : int(a > 0) + int(b > 0);    
    }
    return n;
}
 
inline int kinds(BattleContext *c) {
    int n = 0;
    for (int k = 0; k < 4; k++) n += int(left(c, 0, k) + left(c, 1, k) > 0);
    return n;
}
 
inline void sample(BattleContext *c, int s) {
    auto &m = ledger(c, s);
    for (int j = 0; j < 6; j++) {
        auto &p = c->seerRobot[s].elfPets[j];
        int old = any_int_or(m[253330 + j], p.hp);
        if (j != c->on_stage[s] && old > p.hp && any_int_or(m[253340 + j]))
            m[253320] = any_int_or(m[253320]) + old - std::max(0, p.hp);
        m[253330 + j] = p.hp;
        m[253340 + j] = int(j != c->on_stage[s]);
    }
}
}  
