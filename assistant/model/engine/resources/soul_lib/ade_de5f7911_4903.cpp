 
 
#include "../entry_window.h"
#include "common.h"
#include "published_book.hpp"
#include "../absorb.h"
#include "ade_de5f7911_helpers.h"
namespace {
using namespace ade_de5f7911;
struct Book {
    int entries = 0, triggers = 0;
};
struct Active {
    int last = -1, depth = 0;
    bool high = false, heal = false, drain_pending = false;
};
Active &active(C *c, int s) {
    return data<Active>(c, s, 2509);
}
int depth(C *c, int s) {
    auto &b = active(c, s);
     
    return b.last >= c->roundCount ? b.depth : 0;
}
void activate(C *c, int s, bool entering) {
    auto &book = data<Book>(c, s, 2509, true);
     
    if (entering) {
        ++book.entries;
        if (book.triggers == 6)
            return;
    }
    ++book.triggers;
    auto &b = active(c, s);
    b.depth = std::min(6, book.entries);
     
    b.last = entry_window::first(c) + 1;
}
 
bool below_half(C *c, int s) { return c->getPet(s).hp * 2 < hpmax(c, s); }
 
void drain_book(C *c, int s, int amount) {
    absorb_hp::take(c, s, 1 - s, amount, DamageKind::PERCENT_VALUE);
}
R entry(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
    activate(c, s, true);
    c->register_damage_effect(DamagePhase::CAP, s, DamageEffectCategory::MITIGATE, [](C *w, int side) {
        auto &d = w->resolvedDamage;
        if (d.defenderId == side && depth(w, side) >= 1)
            d.final = std::min(d.final, hpmax(w, side) / 4);
    });
    c->register_damage_effect(DamagePhase::BLOCK, s, DamageEffectCategory::BLOCK, [](C *w, int side) {
        auto &d = w->resolvedDamage;
        if (d.defenderId == side && depth(w, side) >= 3 && w->crit_happened[1 - side])
            d.final = 0;
    });
    c->register_pink_damage_effect(PinkDamagePhase::AMP, s, [](C *w, int side) {
        auto &p = w->resolvedPink;
        if (p.actor == side && depth(w, side) >= 6)
            p.final += p.final * 3 / 10;
    });
    watch(c, s, EventType::EVENT_TAKE_DAMAGE, [s](C *w, const BattleEvent &e) {
        if (e.actor == s && e.target == 1 - s && e.damage_kind == int(DamageKind::NORMAL) &&
            e.amount > 300) {
            active(w, s).high = true;
            active(w, s).drain_pending = true;
        }
    });
    return ok;
}
R start(C *c, A a) {
    int s = resolve_owner_from_args(c, a), t = 1 - s;
    auto &b = active(c, s);
    b.high = b.drain_pending = false;
    if (c->getPet(s).hp * 2 > hpmax(c, s)) {
        bool dropped = false;
        for (int i : {0, 1, 4})
            dropped |= g_core->stat_drop(c, t, i, 1, s) == StatDropResult::SUCCESS;
        if (!dropped) {
            activate(c, s, false);
            g_core->dispel_active_anomalies(c, s);
        }
    }
     
    const auto& slots = c->getPet(s).on_stage_storage;
    auto published = slots.find(published_book::attack);
    if (depth(c, s) >= 2 || (published != slots.end() && any_int_or(published->second) > c->roundCount))
        c->ws.damage_add_pct[s] += 100;
    if (depth(c, s) >= 4) {
        c->heal_mod_pct[t] -= 50;
        b.heal = true;
    }
    return ok;
}
R speed(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
    if (below_half(c, s))
        ++c->ws.preemptive_level[s];
    return ok;
}
R power(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
    if (!attack(c, s))
        return ok;
     
    const auto when = c->currentState;
    Effect fx(2509, 0, s, 0, EffectArgs(std::vector<int>{s}), [](C *w, A args) {
        const int side = args.int_args[0];
        if (below_half(w, side))
            w->ws.skill_power_view[side] = int(w->ws.skill_power_view[side]) * 2;
        return ok;
    });
    auto once = std::make_unique<ContinuousEffect>(fx, when, s, 1, c->roundCount);
    once->once_ = true;
    once->source_id_ = 2509;
    c->passive_effects.register_effect(when, s, std::move(once), c->round_effect_valid_id[s]);
    return ok;
}
R after(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
     
    if (active(c, s).drain_pending) {
        active(c, s).drain_pending = false;
        drain_book(c, s, hpmax(c, 1 - s) / 3);
    }
    if (below_half(c, s) && attack(c, s) && !c->ws.round_taken_attack_damage[1 - s])
        drain_book(c, s, c->getPet(1 - s).hp);
    return ok;
}
R end(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
    if (!active(c, s).high)
        for (int i : {1, 4})
            g_core->stat_change(c, s, i, 1);
    return ok;
}
R tick(C *c, A a) {
    int s = resolve_owner_from_args(c, a);
    auto &b = active(c, s);
    if (b.heal) {
        c->heal_mod_pct[1 - s] += 50;
        b.heal = false;
    }
    if (depth(c, s) >= 5) {
        bool had[5]{};
        for (int i = 0; i < 5; ++i)
            had[i] = c->getPet(1 - s).skills[i].pp > 0;
        g_core->pp_reduce(c, 1 - s, 1);
        for (int i = 0; i < 5; ++i)
            if (had[i])
                g_core->pp_restore_points(c, s, i, 1);
    }
    return ok;
}
}  
SOUL_PROGRAM(
    2509,
    {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &entry, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_ROUND_START, &start, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &speed, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &power, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &power, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &after, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &after, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_ROUND_END, &end, false, false, SoulScope::STAGE, true),
     SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &tick, false, false, SoulScope::STAGE,
                     true)});
