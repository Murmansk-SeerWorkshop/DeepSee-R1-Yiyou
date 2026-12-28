#pragma once
 
namespace moon06 {
inline int mirrors(BattleContext *c, int s) {
    return any_int_or(c->getPet(s).soulmark_storage[2555]);
}
inline int left(BattleContext *c, int s) {
    return any_int_or(c->plugin_storage[2555740 + s]);
}
inline void tick(BattleContext *c, int s) {
    int n = left(c, s);
    if (n <= 0)
        return;
     
     
    g_core->apply_anomaly(c, s, 44, std::min(n, 5), s);
    uint64_t mask = 0;
    for (int i = 0; i < kOfficialAbnormalStatusSlotCount; ++i)
        if (!is_restriction_abnormal_status(static_cast<AbnormalStatusId>(i)))
            mask |= 1ULL << i;
    if (c->getPet(1 - s).soulMark.id == 2555)
        c->grant_immunity(1 - s, ImmunityType::ANOMALY, coverage_all(), mask, 1, 574, true);
}
inline void give(BattleContext *c, int s, int n) {
    if (!n)
        return;
    c->plugin_storage[2555740 + s] = left(c, s) + n;
    if (n < 0 && !left(c, s)) {
        int state = 44;
        g_core->cure_anomalies(c, s, &state, 1);
    }
     
    if (n < 0 || c->plugin_storage.count(2555742 + s))
        return;
    c->plugin_storage[2555742 + s] = true;
    auto step = State::BATTLE_ROUND_START;
    Effect e(574, 0, s, -1, EffectArgs(std::vector<int>{s}), [](BattleContext *w, const EffectArgs &a) {
        tick(w, a.int_args[0]);
        return EffectResult::kOk;
    });
    auto window = std::make_unique<ContinuousEffect>(e, step, s, -1, c->roundCount);
    window->scope_ = EffectScope::TEAM;
    window->source_id_ = 574;
    c->register_skill_effect(step, s, std::move(window));
     
    auto end = State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS;
    Effect expire(574, 0, s, -1, EffectArgs(std::vector<int>{s}), [](BattleContext *w, const EffectArgs &a) {
        int side = a.int_args[0];
        if (left(w, side) > 0) give(w, side, -1);
        return EffectResult::kOk;
    });
    auto timer = std::make_unique<ContinuousEffect>(expire, end, s, -1, c->roundCount);
    timer->scope_ = EffectScope::TEAM;
    timer->source_id_ = 574;
    c->register_skill_effect(end, s, std::move(timer));
}
}  
