 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990711000;     
constexpr int kCountKeyBase = 990712000;     
constexpr int kAuditKeyBase = 990713000;     
constexpr int kPendingKeyBase = 990714000;   

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

struct Row {
    int step = 0;
    int cap = 0;
    int fear_pct = 0;
    int preempt = 0;
    int crit_flag = 0;
    bool valid = false;
};

Row host_row(BattleContext* ctx, int owner, int mark_id) {
    Row r;
    const int slot = ctx->find_pet_with_soulmark(owner, mark_id);
    if (slot < 0 || slot > 5) {
        return r;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() < 5) {
        return r;
    }
    r.step = db[0];
    r.cap = db[1];
    r.fear_pct = db[2];
    r.preempt = db[3];
    r.crit_flag = db[4];
    r.valid = true;
    return r;
}

int attack_count(BattleContext* ctx, int owner) {
    const auto it = ctx->plugin_storage.find(kCountKeyBase + owner);
    return it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
}

 

EffectResult k192_1310_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1310, owner)) {
        return EffectResult::kOk;
    }
    const Row row = host_row(ctx, owner, 1310);
    if (!row.valid || row.step <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 1310)) {
                return;
            }
            const Row r = host_row(wctx, owner, 1310);
            const int count = attack_count(wctx, owner) + 1;
            wctx->plugin_storage[kCountKeyBase + owner] = count;
            wctx->plugin_storage[kAuditKeyBase + owner] =
                std::min(count * r.step, r.cap);    
        },
        WatcherScope::TEAM);
     
    ctx->register_default_damage_effect(
        DamagePhase::AMP, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 1310)) {
                return;
            }
            const Row r = host_row(c, owner, 1310);
            const int boost = std::min(attack_count(c, owner) * r.step, r.cap);
            if (boost > 0) {
                d.addPct += boost;
                d.final = d.final * (100 + boost) / 100;
            }
        });
    return EffectResult::kOk;
}

 

EffectResult k192_1310_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1310)) {
        return EffectResult::kOk;
    }
    const Row row = host_row(ctx, owner, 1310);
    if (ctx->getPet(owner).hp >= ctx->getPet(ctx->opponent(owner)).hp) {
        return EffectResult::kOk;    
    }
    const bool fear_fired = row.fear_pct > 0 && g_core && g_core->apply_anomaly_checked
        && [&] {
             
             
            const int effective = ctx->rewrite_anomaly_chance(
                ctx->opponent(owner), owner, row.fear_pct, ChanceSource::SoulMark);
            return roll_soul_percent(*ctx, 1310, 0, owner, ctx->opponent(owner), effective);
        }();
    if (fear_fired) {
        (void)g_core->apply_anomaly_checked(ctx, ctx->opponent(owner),
                                            static_cast<int>(AbnormalStatusId::Fear),
                                            random_anomaly_duration(), owner,
                                             -1, ChanceSource::SoulMark);
        return EffectResult::kOk;
    }
    if (row.preempt > 0 || row.crit_flag > 0) {
        ctx->plugin_storage[kPendingKeyBase + owner] = 1;
    }
    return EffectResult::kOk;
}

 

EffectResult k192_1310_fmr_consume(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1310)) {
        return EffectResult::kOk;
    }
    const int key = kPendingKeyBase + owner;
    if (!ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(key);
    const Row row = host_row(ctx, owner, 1310);
    if (row.preempt > 0) {
        ctx->ws.preemptive_level[owner] += row.preempt;
    }
    if (row.crit_flag > 0) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1310, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k192_1310_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k192_1310_round_end),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &k192_1310_fmr_consume)});
