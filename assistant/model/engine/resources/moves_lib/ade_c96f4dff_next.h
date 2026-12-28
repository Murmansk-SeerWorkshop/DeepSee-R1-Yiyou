#pragma once
 
 
 
namespace ade_c96f4dff_next {
constexpr int armed = 4865187, wired = 4865189, pending = 992162100, watching = 992162110,
              audit = 992162300;
inline void arm(BattleContext* ctx, int self, int anomaly) {
    auto& mem = ctx->getPet(self).on_stage_storage;
    mem[armed] = anomaly;
    if (!mem.count(wired)) {
        mem[wired] = 1;
        ctx->event_center_.register_watcher(EventType::EVENT_DEATH, self, ctx->roundCount, 0, false,
            [self](BattleContext* c, const BattleEvent& event) {
                const int other = 1 - self;
                if (event.target != other || event.slot != c->on_stage[other]) return;
                auto& state = c->getPet(self).on_stage_storage;
                if (!state.count(armed)) return;
                const auto& hit = c->last_landed_hit[other][event.slot];
                const bool pink = hit.valid && hit.round == c->roundCount && hit.actor == self &&
                    hit.actor_slot == c->on_stage[self] &&
                    (hit.kind == int(DamageKind::FIXED) || hit.kind == int(DamageKind::PERCENT_VALUE) ||
                     hit.kind == int(DamageKind::PERCENT));
                if (event.actor != self && !pink) return;
                c->plugin_storage[pending + self] = state.at(armed);
                state.erase(armed);
            }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[self], 2162);
    }
    if (!ctx->plugin_storage.emplace(watching + self, 1).second) return;
    ctx->event_center_.register_watcher(EventType::EVENT_ENTER_STAGE, self, ctx->roundCount, 0, false,
        [self](BattleContext* c, const BattleEvent& event) {
            if (event.actor != 1 - self) return;
            auto it = c->plugin_storage.find(pending + self);
            if (it == c->plugin_storage.end()) return;
            const int id = any_int_or(it->second, -1);
            c->plugin_storage.erase(it);
            if (id < 0) return;
            const auto r = g_core->apply_anomaly_checked(c, event.actor, id, random_anomaly_duration(),
                                                         self, 100, ChanceSource::Skill);
            c->plugin_storage[audit + event.actor] = (r == ApplyAnomalyResult::SUCCESS
                || r == ApplyAnomalyResult::REPLACED_EXISTING
                || r == ApplyAnomalyResult::DURATION_EXTENDED) ? 1 : 0;
        }, WatcherScope::TEAM, 0, 2162);
}
}
