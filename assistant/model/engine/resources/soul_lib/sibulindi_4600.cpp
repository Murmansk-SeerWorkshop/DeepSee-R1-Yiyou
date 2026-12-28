 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <effects/future_link.h>

#include "common.h"
#include <effects/spirit_lifecycle.h>

namespace {

constexpr int kMarkId = 2197;                  
constexpr int kMirrorNodeId = kMarkId * 100 + 90;    
constexpr int kArmGuardKey = 990219701;        
constexpr int kOnStageSnapKey = 990219711;     

EffectResult sibulindi_2197_link_restraint(BattleContext* ctx, const EffectArgs& args);

 
void sync_stats_to_incoming(BattleContext* ctx, int side, int sib_slot, int incoming_slot) {
    const int lv = future_link_level(ctx, side, incoming_slot);
    if (lv <= 0) {
        return;    
    }
    ElfPet& sib = ctx->seerRobot[side].elfPets[sib_slot];
    ElfPet& nxt = ctx->seerRobot[side].elfPets[incoming_slot];
    if (lv >= 3) {    
        const int sib_max = resolve_pet_max_hp(sib);
        const int nxt_max = resolve_pet_max_hp(nxt);
        if (sib_max > nxt_max && g_core && g_core->raise_max_hp_flat) {
            g_core->raise_max_hp_flat(ctx, side, incoming_slot, sib_max - nxt_max);
        } else if (nxt_max > sib_max && g_core && g_core->reduce_max_hp_flat) {
            g_core->reduce_max_hp_flat(ctx, side, incoming_slot, nxt_max - sib_max,  1);
        }
    }
    if (lv >= 2) {    
        nxt.hp = std::min(sib.hp, resolve_pet_max_hp(nxt));
    }
    if (lv >= 1) {    
        for (std::size_t i = 0; i < nxt.skills.size() && i < sib.skills.size(); ++i) {
            const int src = sib.skills[i].pp;
            if (src >= 0) {
                nxt.skills[i].pp = std::min(src, nxt.skills[i].maxPP);
            }
        }
    }
}

 
EffectResult sibulindi_2197_link_restraint(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
     
    int sib_side = -1;
    int bucket_owner = -1;
    int sib_slot = -1;
    if (args.int_args && args.int_count >= 3) {
        sib_side = args.int_args[0];
        bucket_owner = args.int_args[1];
        sib_slot = args.int_args[2];
    }
    if (sib_side < 0 || sib_side > 1 || bucket_owner != (1 - sib_side)) {
        return EffectResult::kOk;
    }
     
    int mover = -1;
    if (ctx->currentState == State::BATTLE_FIRST_SKILL_EFFECT) {
        mover = ctx->is_second_mover(0) ? 1 : 0;
    } else if (ctx->currentState == State::BATTLE_SECOND_SKILL_EFFECT) {
        if (ctx->is_second_mover(0) == ctx->is_second_mover(1)) {
            return EffectResult::kOk;
        }
        mover = ctx->is_second_mover(0) ? 0 : 1;
    } else {
        return EffectResult::kOk;
    }
    if (mover != bucket_owner || !g_core || !g_core->restraint_multiplier) {
        return EffectResult::kOk;
    }
     
    if (ctx->find_pet_with_soulmark(sib_side, kMarkId) != sib_slot) {
        return EffectResult::kOk;
    }
     
    const int idx = ctx->roundChoice[mover][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(mover).skills.size())) {
        return EffectResult::kOk;
    }
    const Skills& used = ctx->getPet(mover).skills[static_cast<std::size_t>(idx)];
    if (used.type == SkillType::Attribute) {
        return EffectResult::kOk;
    }
    if (!ctx->ws.skill_resolution_flags[mover].allowAttackDamagePipeline) {
        return EffectResult::kOk;
    }
     
    const int defender_slot = ctx->on_stage[sib_side];
    if (future_link_level(ctx, sib_side, defender_slot) <= 0) {
        return EffectResult::kOk;
    }
     
     
    double best = -1.0;
    int best_slot = -1;
    for (int slot = 0; slot < 6; ++slot) {
        if (future_link_level(ctx, sib_side, slot) <= 0) {
            continue;
        }
        const ElfPet& ally = ctx->seerRobot[sib_side].elfPets[slot];
        if (ally.hp <= 0 || ctx->is_vanished(sib_side, slot)) {
            continue;
        }
         
        int def_elem[2];
        if (slot == defender_slot) {
            def_elem[0] = ctx->ws.view_elementalAttributes[sib_side][0];
            def_elem[1] = ctx->ws.view_elementalAttributes[sib_side][1];
        } else {
            def_elem[0] = ally.elementalAttributes[0];
            def_elem[1] = ally.elementalAttributes[1];
        }
        const double m = g_core->restraint_multiplier(ctx->ws.skill_element_view[mover], def_elem);
        if (best < 0.0 || m < best) {
            best = m;
            best_slot = slot;
        }
    }
    if (best_slot < 0) {
        return EffectResult::kOk;
    }
     
     
    ctx->ws.restraint_view[mover] = best;
     
    future_link_set_level(ctx, sib_side, best_slot,
                          future_link_level(ctx, sib_side, best_slot) - 1);
    return EffectResult::kOk;
}

 
void on_death(BattleContext* wctx, const BattleEvent& ev, int sib_side, int sib_slot) {
    if (ev.target != sib_side || ev.slot < 0 || ev.slot > 5) {
        return;
    }
    if (ev.slot == sib_slot) {
         
        for (int slot = 0; slot < 6; ++slot) {
            if (slot == sib_slot) {
                continue;
            }
            const int lv = future_link_level(wctx, sib_side, slot);
            if (lv <= 0) {
                continue;
            }
            future_link_set_level(wctx, sib_side, slot, 0);
            ElfPet& ally = wctx->seerRobot[sib_side].elfPets[slot];
            if (ally.hp <= 0) {
                continue;    
            }
            if (slot == wctx->on_stage[sib_side] && g_core && g_core->heal_amount) {
                g_core->heal_amount(wctx, sib_side, 300 * lv);
            } else {
                ally.hp = std::min(ally.hp + 300 * lv, resolve_pet_max_hp(ally));
            }
            for (Skills& s : ally.skills) {
                if (s.pp >= 0) {
                    s.pp = std::min(s.maxPP, s.pp + lv);
                }
            }
        }
        return;
    }
     
    future_link_set_level(wctx, sib_side, ev.slot, 0);
}

void on_enter_stage(BattleContext* wctx, const BattleEvent& ev, int sib_side, int sib_slot) {
    const int actor = ev.actor;
    if (actor < 0 || actor > 1 || actor != sib_side) {
        return;    
    }
    const int snap_key = kOnStageSnapKey + actor;
    int departer = -1;
    if (wctx->plugin_storage.count(snap_key)) {
        departer = any_int_or(wctx->plugin_storage[snap_key]);
    }
    const int entering = wctx->on_stage[actor];
    if (departer >= 0 && departer <= 5 && departer != entering) {
         
        if (departer == sib_slot && ev.switch_cause == static_cast<int>(SwitchCause::ACTIVE)) {
            sync_stats_to_incoming(wctx, actor, sib_slot, entering);
        }
    }
    wctx->plugin_storage[snap_key] = entering;
}

 
EffectResult sibulindi_2197_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int self_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || self_slot < 0) {
        return EffectResult::kOk;
    }
    const int guard = kArmGuardKey + owner;
    if (ctx->plugin_storage.count(guard)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[guard] = true;

     
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == self_slot) {
            continue;
        }
        auto& storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
        if (!storage.count(kFutureLinkLevelKey)) {
            storage[kFutureLinkLevelKey] = kFutureLinkMaxLevel;
        }
    }
     
    ctx->plugin_storage[kOnStageSnapKey + owner] = ctx->on_stage[owner];

     
     
     
    {
        const int foe = 1 - owner;
        auto make_mirror = [&](State st) {
            Effect wrapper(kMirrorNodeId, 0, foe,  -1,
                           EffectArgs(std::vector<int>{owner, foe, self_slot}),
                           &sibulindi_2197_link_restraint);
            auto ce = std::make_unique<ContinuousEffect>(
                wrapper, st, foe,  -1, ctx->roundCount);
            ce->source_id_ = kMarkId;
            ce->scope_ = EffectScope::TEAM;    
            ce->once_ = false;
            ctx->register_soulmark_effect(st, foe, std::move(ce));
        };
        make_mirror(State::BATTLE_FIRST_SKILL_EFFECT);
        make_mirror(State::BATTLE_SECOND_SKILL_EFFECT);
    }

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,
         0,  false,
        [owner, self_slot](BattleContext* wctx, const BattleEvent& ev) {
            on_death(wctx, ev, owner, self_slot);
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,
         0,  false,
        [owner, self_slot](BattleContext* wctx, const BattleEvent& ev) {
            on_enter_stage(wctx, ev, owner, self_slot);
        },
        WatcherScope::TEAM);

    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &sibulindi_2197_arm,
                               false,  false, SoulScope::ROSTER)});
