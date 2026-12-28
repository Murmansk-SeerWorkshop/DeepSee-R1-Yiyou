 
#include "ade_fa7053b3_common.h"
#include "../round_end_116A.h"
#include <primitives/ade_fa7053b3_skill_heal.h>
namespace {
using namespace ade_fa7053b3;
R borrow(C *c, A a) {
    int s = a.int_args[0], t = 1 - s;
    if (!has(c, t)) return ok;
    auto &v = c->ws.battle_attrs[t];
    int k = c->ws.skill_type_view[s];
    if (k < 0 || k > 1) return ok;
    int n = std::max(v.arr[0], v.arr[1]);
    c->ws.battle_attrs[s].arr[k] += n;
    later(c, s, 2524, after(c),
          [](C *b, A p) {
              b->ws.battle_attrs[p.int_args[0]].arr[p.int_args[2]] -= p.int_args[3];
              return ok;
          },
          {s, t, k, n});
    return ok;
}
R reset_both(C *c, A a) {
    int s = a.int_args[0], t = 1 - s, n = 0;
    for (int i : {s, t}) {
        n += g_core->clear_stat_boosts_as(c, i, s);
        n += g_core->clear_stat_drops(c, i);
        int shield = c->getPet(i).shield_bank_.total();
        if (shield) n += g_core->consume_shield(c, i, shield, nullptr);
    }
     
    if (!n) return ok;
    if (!g_core->attach_random_anomalies(c, t, anomaly_pool_all(), 2, 100, s, ChanceSource::Skill).landed)
         
         
        before_countdown::enqueue(c, s, 1294, [](C* end, A args) {
            const int i = args.int_args[0];
            if (end->on_stage[i] != args.int_args[1]) return ok;
            skill_heal::Scope source(end, i);
            g_core->drain_hp(end, i, 1-i, 3);
            return ok;
        });
    return ok;
}
R reverse(C *c, A a) {
    int s = a.int_args[0];
    if (!executed_skill_is_attack(c, s)) return reset_both(c, a);
     
    Effect fx(1294, 0, s, 0, EffectArgs(std::vector<int>{s, 1 - s}), reset_both);
    auto node = std::make_unique<ContinuousEffect>(fx, after(c), s, 1, c->roundCount);
    node->once_ = true;
    c->register_skill_effect(after(c), s, std::move(node));
    return ok;
}
}  
SKILL_EFFECT(2524, borrow)
SKILL_EFFECT(1294, reverse)
