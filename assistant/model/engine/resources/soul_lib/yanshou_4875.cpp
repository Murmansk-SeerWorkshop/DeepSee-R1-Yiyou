 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
 
STATE_DISPLAY(4875001, "神惧劫炎剩余回合", "int")
#include "../moves_lib/ade_d43d5761_carrier.h"
#include <effects/burn_perception.h>
#include "../burn_trio_runtime.h"

namespace {

 
 
constexpr int kYanshouConvArmedKey = 2483;

constexpr int kBurnId = static_cast<int>(AbnormalStatusId::Burn);

bool yanshou_on_stage(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kYanshouPetId;
}

 
void arm_burn_conversion(BattleContext* ctx, int owner) {
    ElfPet& host = ctx->getPet(owner);
    if (host.on_stage_storage.count(kYanshouConvArmedKey)) {
        return;    
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (id == kBurnId) {
            continue;    
        }
        ctx->anomaly_conversion[owner][id] = kBurnId;
    }
    host.on_stage_storage[kYanshouConvArmedKey] = 1;
}

void yanshou_react_to_attack(BattleContext* ctx, int side);

EffectResult yanshou_enter(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (!yanshou_on_stage(ctx, side)) return EffectResult::kOk;
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, side, ctx->roundCount, 0, false,
        [side](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1 - side && !ev.used_attribute && yanshou_on_stage(c, side)
                && c->getPet(side).hp > 0)
                yanshou_react_to_attack(c, side);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[side], kYanshouMarkId);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_APPLIED, side, ctx->roundCount, 0, false,
        [side](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != side || ev.amount != kBurnId ||
                !c->getPet(side).on_stage_storage.erase(kYanshouConvArmedKey)) return;
            c->anomaly_conversion[side].clear();
            c->abnormal_status_end_round[side][kBurnId] = c->roundCount + 2;
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[side], kYanshouMarkId);
    if (ctx->plugin_storage.count(kYanshouPipelineWiredKey)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kYanshouPipelineWiredKey] = true;
    for (int owner = 0; owner < 2; ++owner) {
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (yanshou_shenju_rounds(c->getPet(bucket_owner)) <= 0) {
                    return;
                }
                d.addPct += 100;
                d.final = d.final * 2;
            });
    }
    return EffectResult::kOk;
}

 
EffectResult yanshou_move_right(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !yanshou_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    if (yanshou_shenju_rounds(ctx->getPet(side)) > 0) {
        ctx->ws.preemptive_level[side] += 2;
    }
    return EffectResult::kOk;
}

 
EffectResult yanshou_first_after_action(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !yanshou_on_stage(ctx, side)) {
        return EffectResult::kOk;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (first == side && ctx->roundChoice[side][0] == 1  ) {
        yanshou_set_first_mover_round(ctx->getPet(side), ctx->roundCount);
    }
    return EffectResult::kOk;
}

 
 
void yanshou_react_to_attack(BattleContext* ctx, int side) {
    const int opp = 1 - side;
    if (!g_core || !g_core->apply_anomaly) {
        return;
    }
    const ApplyAnomalyResult r =
        g_core->apply_anomaly(ctx, opp, kBurnId,  -1, side);
    const bool landed = anomaly_triggered(r);
    if (!landed && g_core->break_round_effects) {
         
        g_core->break_round_effects(ctx, opp);
    }
    if (!is_burn_effective(ctx, side)) {
        arm_burn_conversion(ctx, side);
    }
}

 
EffectResult yanshou_round_end(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1 || !yanshou_on_stage(ctx, side) || !g_core) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
    ElfPet& host = ctx->getPet(side);
    ElfPet& foe = ctx->getPet(opp);
    const bool was_active = yanshou_shenju_rounds(host) > 0;

    if (was_active) {
         
        if (yanshou_first_mover_round(host) == ctx->roundCount
            && is_real_burn(ctx, opp)) {
            ctx->abnormal_status_end_round[opp][kBurnId] += 1;
            yanshou_set_shenju_rounds(host, yanshou_shenju_rounds(host) - 1);
        }
         
        yanshou_set_shenju_rounds(host, yanshou_shenju_rounds(host) - 1);
    }

     
    if (is_burn_effective(ctx, opp)) {
         
        yanshou_set_shenju_rounds(host, was_active ? yanshou_shenju_rounds(host) + 1 : 3);
    } else if (g_core->heal_amount) {
         
        const int before = host.hp;
        g_core->heal_amount(ctx, side, resolve_pet_max_hp(host) / 3);
        const int healed = host.hp - before;
        const int foe_hp_before = foe.hp;
        if (healed > 0 && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, side);
        }
         
        if (foe.hp == foe_hp_before) {
            host.shield_bank_.add(ShieldBank::kSoulShieldPriority,
                                  resolve_pet_max_hp(host) / 3, kYanshouMarkId,
                                   0);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult yanshou_pp_after_round(BattleContext* ctx, const EffectArgs& args) {
    const int side = resolve_owner_from_args(ctx, args);
    if (!yanshou_on_stage(ctx, side)) return EffectResult::kOk;
    ElfPet& host = ctx->getPet(side);
    ElfPet& foe = ctx->getPet(1 - side);
    if (yanshou_shenju_rounds(host) > 0) {
        const int n = std::min(host.skills.size(), foe.skills.size());
        for (std::size_t i = 0; i < n; ++i) {
            const Skills& mine = host.skills[i];
            Skills& theirs = foe.skills[i];
            if (mine.id <= 0 || theirs.id <= 0 || mine.pp < 0 || theirs.pp < 0) {
                continue;    
            }
            const int my_lost = mine.maxPP - mine.pp;
            const int their_lost = theirs.maxPP - theirs.pp;
            if (my_lost > their_lost) {
                theirs.pp = std::max(0, theirs.pp - (my_lost - their_lost));
            }
        }
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kYanshouMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &yanshou_enter,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &yanshou_move_right,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &yanshou_first_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &yanshou_pp_after_round,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &yanshou_round_end,
                               false,  false, SoulScope::STAGE)});
