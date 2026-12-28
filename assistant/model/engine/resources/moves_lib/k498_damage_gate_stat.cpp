 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {
constexpr int kOfficialToEngine[6] = {0, 2, 1, 3, 4, 5};

EffectResult remove_damage_watch(BattleContext* ctx, const EffectArgs& args) {
    if (ctx && args.int_args && args.int_count >= 2) {
        ctx->event_center_.remove_watcher(args.int_args[1]);
    }
    return EffectResult::kOk;
}

EffectResult effect_518_damage_gate_stat(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 518, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args && args.int_count >= 5, 518, args,
                     "518布局=[owner,target,阈值,官方能力槽,变化量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int official_slot = args.int_args[3];
    const int delta = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && target >= 0 && target < 2 && owner != target,
                     518, args, "需要不同的双方");
    EFFECT_ARG_GUARD(threshold >= 0 && official_slot >= 0 && official_slot < 6,
                     518, args, "阈值非负，官方能力槽0..5");
    if (!g_core || !g_core->stat_change || delta == 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const int stat = kOfficialToEngine[official_slot];
    const int round = ctx->roundCount;
    const int seq = ctx->skill_use_seq[owner];
     
    const auto watch_id = std::make_shared<int>(0);
    *watch_id = ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, round,  1,  false,
        [owner, target, threshold, stat, delta, round, seq, watch_id]
        (BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount != round || c->skill_use_seq[owner] != seq) return;
            if (ev.actor != owner || ev.target != target) return;
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) return;
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) return;
            c->event_center_.remove_watcher(*watch_id);
            if (ev.amount > threshold && c->getPet(owner).hp > 0) {
                (void)g_core->stat_change(c, owner, stat, delta);
            }
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner]);

     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect cleanup(518, 0, owner,  0,
                       EffectArgs(std::vector<int>{owner, *watch_id}), &remove_damage_watch);
        auto ce = std::make_unique<ContinuousEffect>(cleanup, st, owner, 1, round);
        ce->source_id_ = 518;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}
}   

SKILL_EFFECT(518, effect_518_damage_gate_stat)
