 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 834;
constexpr int kWiredKeyBase = 990760300;    

struct K232Runtime {
    bool watcher_armed = false;
};

K232Runtime& k232_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K232Runtime{};
    }
    return std::any_cast<K232Runtime&>(storage[kMarkId]);
}

 
struct K232Row {
    int sleep_pct = 35;
    int break_pct = 50;
    int drain_denom = 3;
};

K232Row k232_read_row(BattleContext* ctx, int owner) {
    K232Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.sleep_pct = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.break_pct = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        row.drain_denom = db[2];
    }
    return row;
}

 

EffectResult k232_834_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K232Runtime& rt = k232_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    if (!g_core->apply_anomaly_checked || !g_core->stat_change
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    const K232Row row = k232_read_row(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, row](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                wctx, wctx->opponent(owner),
                static_cast<int>(AbnormalStatusId::Sleep),
                random_anomaly_duration(), owner, row.sleep_pct,
                ChanceSource::SoulMark);
            if (anomaly_triggered(r)) {
                return;
            }
             
            (void)g_core->stat_change(wctx, owner, 1, 1);
            (void)g_core->stat_change(wctx, owner, 4, 1);
            const int opp = wctx->opponent(owner);
            if (roll_soul_percent(*wctx, kMarkId, 0, owner, opp, row.break_pct)) {
                (void)g_core->break_round_effects(wctx, opp);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult k232_834_on_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->deal_pink_damage
        || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    const bool second = ctx->currentState == State::BATTLE_SECOND_ON_SKILL_HIT;
    int mover = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (second) {
        mover = 1 - mover;
    }
    if (mover != owner) {
        return EffectResult::kOk;    
    }
    if (ctx->ws.skill_exec_result[mover] == SkillExecResult::SKILL_INVALID) {
        return EffectResult::kOk;    
    }
    if (ctx->ws.skill_type_view[mover] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;    
    }
    const int victim = 1 - owner;
    if (!g_core->has_active_anomaly(ctx, victim,
                                    static_cast<int>(AbnormalStatusId::Sleep))) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const K232Row row = k232_read_row(ctx, owner);
    const int max_hp = resolve_pet_max_hp(self);
    const int amount = row.drain_denom > 0 ? max_hp / row.drain_denom : 0;
    if (amount > 0) {
        (void)g_core->deal_pink_damage(ctx, victim, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k232_834_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &k232_834_on_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &k232_834_on_hit,
                         false,  false, SoulScope::STAGE,
                         true)});
