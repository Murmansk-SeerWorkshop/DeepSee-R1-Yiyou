 
#include "limited_skill.h"
#include "../ade_461c430c_common.h"
static void armCrit(BattleContext *b, int s, int n) {
    b->getPet(s).on_stage_storage[227100] = n;
    limited_skill::watch(b, s, 2271, EventType::EVENT_BEFORE_SKILL_HIT, WatcherScope::ON_STAGE, 0,
                         [s](BattleContext *x, const BattleEvent &ev) {
                             if (ev.actor != s || !selected_skill_is_attack(x, s))
                                 return false;
                             x->ws.must_crit[s] = true;
                             auto &count = x->getPet(s).on_stage_storage[227100];
                             int left = any_int_or(count) - 1;
                             count = left;
                             return left <= 0;
                         });
}
static EffectResult boostLost(BattleContext *c, const EffectArgs &a) {
    auto v = a.int_args;
    int s = v[0], pct = v[3], id = v[4], n = v[5];
     
     
    const int start = c->round_effect_start_round(s, v[2]);
     
    register_round_effect(c, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, s, 2271, v[2],
                          {s}, [](BattleContext *, const EffectArgs &) { return a17::ok; });
    limited_skill::watch(c, s, 2271, EventType::EVENT_BREAK, WatcherScope::ON_STAGE,
                         start + v[2] - c->roundCount, [s](BattleContext *b, const BattleEvent &e) {
                             if (e.target != s)
                                 return false;
                             limited_skill::cancel(b, s, 2271, EventType::EVENT_STAT_BOOSTS_LOST);
                             return true;
                         });
    limited_skill::during(
        c, s, 2271, EventType::EVENT_STAT_BOOSTS_LOST, v[2],
        [=](BattleContext *b, const BattleEvent &e) {
            if (e.target != s)
                return;
            if (a17::status(b, s, id, ChanceSource::Skill, pct))
                return;
            armCrit(b, s, n);
        },
        false);
    return a17::ok;
}
SKILL_EFFECT(2271, boostLost)
