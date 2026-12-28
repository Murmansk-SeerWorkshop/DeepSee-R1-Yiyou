 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
 
 
constexpr int kMortarionMarkId = 2142;
constexpr int kEntranceHood = 300;

 
EffectResult soulmark_4541_entrance_hood(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int self_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || self_slot < 0) {
        return EffectResult::kOk;
    }
     
     
    ShieldBank& hood = ctx->seerRobot[owner].elfPets[self_slot].hood_bank_;
    hood.refresh_source(kMortarionMarkId, kEntranceHood);
    if (hood.quantity_of(kMortarionMarkId) == 0) {
        hood.add(ShieldBank::kSoulShieldPriority, kEntranceHood, kMortarionMarkId,
                  0);    
    }
    return EffectResult::kOk;
}

 
 
void mortarion_exit_clear_hood(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        if (pet.soulMark.id == kMortarionMarkId) {
            pet.hood_bank_.refresh_source(kMortarionMarkId, 0);
        }
    }
}

 
EffectResult soulmark_4541_defeat_retrigger(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int subject_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || subject_slot < 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_vanished(owner, subject_slot)) {
        return EffectResult::kOk;    
    }
    if (find_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;    
    }
     
    if (g_core && g_core->retrigger_entrance) {
        g_core->retrigger_entrance(ctx, owner, subject_slot);
    }
     
    ctx->grant_immunity(owner, ImmunityType::DAMAGE, coverage_all(),
                         0,  0,
                         0,  
                         false, EffectScope::ON_STAGE,  1,
                         kMortarionMarkId);
    return EffectResult::kOk;
}

 
 
bool foe_has_round_effects(BattleContext* ctx, int owner) {
    const int foe = 1 - owner;
    return ctx->has_round_effects(foe) || ctx->rule_center_.has_round_type(foe);
}

 
EffectResult soulmark_4541_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int self_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || self_slot < 0 || ctx->on_stage[owner] != self_slot) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[self_slot];
    if (self.hood_bank_.quantity_of(kMortarionMarkId) <= 0) {
        return EffectResult::kOk;    
    }

     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  1,
                         kMortarionMarkId,  false,
                        EffectScope::ON_STAGE,  0,
                         kMortarionMarkId);

     
    if (g_core && g_core->apply_anomaly) {
        if (!foe_has_round_effects(ctx, owner)) {
            g_core->apply_anomaly(ctx, 1 - owner, static_cast<int>(AbnormalStatusId::Bind),
                                   2,  owner);
        } else {
            for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {    
                if (g_core->stat_change) {
                    g_core->stat_change(ctx, owner, stat,  +1);
                }
            }
        }
    }

     
    const int watch_key = 990454101 + owner;
    if (!ctx->plugin_storage.count(watch_key)) {
        ctx->plugin_storage[watch_key] = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_HIT, owner, ctx->roundCount,
             0,  false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor != 1 - owner || !g_core || !g_core->stat_drop) {
                    return;
                }
                 
                const int slot = wctx->on_stage[owner];
                if (wctx->seerRobot[owner].elfPets[slot].hood_bank_.quantity_of(kMortarionMarkId)
                    <= 0) {
                    return;
                }
                 
                if (wctx->ws.skill_type_view[ev.actor]
                    == static_cast<int>(SkillType::Attribute)) {
                    return;
                }
                g_core->stat_drop(wctx, ev.actor,  4  ,  2,
                                   owner);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_4541_not_defeat(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int subject_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || subject_slot < 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_vanished(owner, subject_slot)) {
        return EffectResult::kOk;
    }
    if (find_defeated_foe_slot(ctx, owner) >= 0) {
        return EffectResult::kOk;    
    }
    const int foe = 1 - owner;
     
    if (ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]].hp <= 0) {
        return EffectResult::kOk;
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(foe, stat) < 0) {
            if (g_core && g_core->apply_anomaly) {
                g_core->apply_anomaly(ctx, foe, static_cast<int>(AbnormalStatusId::Fear),
                                       2,  owner);
            }
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMortarionMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4541_entrance_hood,
                               false,  true, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4541_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OPPONENT_DEFEAT_STATUS, &soulmark_4541_defeat_retrigger,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OPPONENT_DEFEAT_STATUS, &soulmark_4541_not_defeat,
                               false,  false, SoulScope::STAGE)});
SOUL_MARK_HOOKS(kMortarionMarkId, nullptr, &mortarion_exit_clear_hood);
