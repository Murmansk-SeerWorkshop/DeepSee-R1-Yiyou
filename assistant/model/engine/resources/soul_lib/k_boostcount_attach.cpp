 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark877 = 877;
constexpr int kMark911 = 911;
constexpr int kMark946 = 946;

constexpr int kBattleStatSlots = 5;    
constexpr int kSpeedSlot = 4;
constexpr int kArmKeyBase = 990846000;   

struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, int owner, int mark_id) {
    HostRow row;
    if (!ctx || owner < 0 || owner > 1) {
        return row;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, mark_id);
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

int positive_level_count(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < kBattleStatSlots; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

void attach_fixed(BattleContext* ctx, int owner, int amount) {
    if (amount > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, ctx->opponent(owner), amount,
                                       DamageKind::FIXED, owner);
    }
}

 
bool wire_once(BattleContext* ctx, int mark_id, int owner) {
    const int key = kArmKeyBase + mark_id * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return false;
    }
    ctx->plugin_storage.emplace(key, 1);
    return true;
}

 
EffectResult k346_877_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !wire_once(ctx, kMark877, owner)) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark877)) {
                return;
            }
            const HostRow row = host_row(c, owner, kMark877);
            const int per = db_at(row, 0, 75);
            const int chance = db_at(row, 1, 50);
            const int opp = c->opponent(owner);
            const int boosts = positive_level_count(c, opp);
            if (boosts > 0) {
                attach_fixed(c, owner, boosts * per);
            } else if (chance > 0 && g_core->apply_anomaly_checked) {
                (void)g_core->apply_anomaly_checked(
                    c, opp, static_cast<int>(AbnormalStatusId::Petrify),
                    random_anomaly_duration(), owner, chance, ChanceSource::SoulMark);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k346_911_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !wire_once(ctx, kMark911, owner)) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark911)) {
                return;
            }
            const HostRow row = host_row(c, owner, kMark911);
            const int per = db_at(row, 0, 60);
            const int boosts = positive_level_count(c, owner)
                             + positive_level_count(c, c->opponent(owner));
            attach_fixed(c, owner, boosts * per);
        });
    return EffectResult::kOk;
}

EffectResult k346_911_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark911)) {
        return EffectResult::kOk;
    }
    bool has_drop = false;
    for (int i = 0; i < kBattleStatSlots; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            has_drop = true;
            break;
        }
    }
    if (has_drop) {
        (void)g_core->clear_stat_drops(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult k346_946_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark946)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, owner, kMark946);
    const int delta = db_at(row, 0, 2);    
    if (delta > 0) {
        (void)g_core->stat_change(ctx, owner, kSpeedSlot, delta);
    }
    return EffectResult::kOk;
}

EffectResult k346_946_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !wire_once(ctx, kMark946, owner)) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark946)) {
                return;
            }
            const HostRow row = host_row(c, owner, kMark946);
            const int per = db_at(row, 1, 100);
            const int level = c->ability_levels[owner][kSpeedSlot];
            if (level > 0) {
                attach_fixed(c, owner, level * per);
            }
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMark877,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k346_877_arm,
                         false,  true, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(kMark911,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k346_911_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k346_911_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(kMark946,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k346_946_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k346_946_round_start,
                         false,  false, SoulScope::STAGE,
                         true)});
