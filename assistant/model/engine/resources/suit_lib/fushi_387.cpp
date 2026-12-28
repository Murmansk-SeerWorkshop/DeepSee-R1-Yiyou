 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kSuitFushi = 387;
constexpr int kNodeInstall = 0;    
constexpr int kNodeRoundStart = 1;

 
EffectResult fushi_install(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kSuitFushi * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[key] = true;

    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT,
        owner,
        ctx->roundCount,
         0,    
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core) {
                return;
            }
             
            if (ev.actor < 0 || ev.actor > 1 || ev.actor == owner) {
                return;
            }
            if (wctx->ws.skill_type_view[ev.actor] == static_cast<int>(SkillType::Attribute)) {
                return;
            }
             
             
            const ApplyAnomalyResult r =
                g_core->apply_anomaly(wctx, ev.actor, static_cast<int>(AbnormalStatusId::Paralysis),
                                       2, owner);
            const bool landed = (r == ApplyAnomalyResult::SUCCESS
                                 || r == ApplyAnomalyResult::REPLACED_EXISTING
                                 || r == ApplyAnomalyResult::DURATION_EXTENDED);
            if (landed) {
                return;
            }
             
            ElfPet& attacker = on_stage_pet(wctx, ev.actor);
            const int max_hp = resolve_pet_max_hp(attacker);
            if (max_hp <= 0) {
                return;
            }
            g_core->reduce_max_hp_flat(wctx, ev.actor, wctx->on_stage[ev.actor],
                                       max_hp / 6,  1);
        },
        WatcherScope::TEAM,
         0
    );
    return EffectResult::kOk;
}

 
EffectResult fushi_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.defense_ignore_pct[1 - owner] = 15;
    return EffectResult::kOk;
}

}   

SUIT_PROGRAM(kSuitFushi,
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &fushi_install,
                              false,  true),
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &fushi_round_start))
