 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <functional>

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1642;
constexpr int kSelfBoostSlotChanceSite = 0;
constexpr int kFoeDropSlotChanceSite = 1;
constexpr int kFearId = static_cast<int>(AbnormalStatusId::Fear);

 
constexpr int kWiredKeyBase = 990385000;    
constexpr int kHitRoundKeyBase = 990385100;   

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    const auto* p = std::any_cast<int>(&it->second);
    return p ? *p : 0;
}

 
 
bool any_level_sign(BattleContext* ctx, int side, bool positive) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (positive ? (ctx->ability_levels[side][i] > 0)
                     : (ctx->ability_levels[side][i] < 0)) {
            return true;
        }
    }
    return false;
}

 
void for_random_slots(BattleContext& ctx, int subsite, int owner, int target,
                      int count, const std::function<void(int)>& fn) {
    bool picked[6] = {};
    int done = 0;
    while (done < count && done < 6) {
        const int slot = choose_soul_range(ctx, kMarkId, subsite, owner, target, 0, 5);
        if (picked[slot]) {
            continue;
        }
        picked[slot] = true;
        fn(slot);
        ++done;
    }
}

 
EffectResult k385_1642_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
     
     
    ctx->plugin_storage[kHitRoundKeyBase + owner] = -1;
    const HostRow row = host_row(ctx, a, kMarkId);
    const int fear_pct = db_at(row, 5, 70);

     
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            c->plugin_storage[kHitRoundKeyBase + owner] = c->roundCount;
        });

     
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, fear_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core ||
                !g_core->apply_anomaly_checked) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int opp = 1 - owner;
            if (!any_level_sign(c, opp,  false)) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(c, opp, kFearId,
                                                random_anomaly_duration(), owner,
                                                fear_pct, ChanceSource::SoulMark);
        });
    return EffectResult::kOk;
}

 
EffectResult k385_1642_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (!any_level_sign(ctx, owner,  true)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int dodge_pct = db_at(row, 4, 70);
    ctx->ws.dodge_rate[owner] = dodge_pct / 100.0f;
    return EffectResult::kOk;
}

 
EffectResult k385_1642_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int self_count = db_at(row, 0, 3);
    const int foe_count = db_at(row, 2, 3);
    const int opp = 1 - owner;
    const bool hit_this_round =
        read_int(ctx, kHitRoundKeyBase + owner) == ctx->roundCount;
    if (hit_this_round) {
        if (self_count >= 6) {
            for (int i = 0; i < 6; ++i) {
                (void)g_core->stat_change(ctx, owner, i, 1);
            }
        } else {
            for_random_slots(*ctx, kSelfBoostSlotChanceSite, owner, owner, self_count, [&](int slot) {
                (void)g_core->stat_change(ctx, owner, slot, 1);
            });
        }
    } else {
        if (foe_count >= 6) {
            for (int i = 0; i < 6; ++i) {
                (void)g_core->stat_drop(ctx, opp, i, 1, owner);
            }
        } else {
            for_random_slots(*ctx, kFoeDropSlotChanceSite, owner, opp, foe_count, [&](int slot) {
                (void)g_core->stat_drop(ctx, opp, slot, 1, owner);
            });
        }
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k385_1642_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k385_1642_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k385_1642_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
