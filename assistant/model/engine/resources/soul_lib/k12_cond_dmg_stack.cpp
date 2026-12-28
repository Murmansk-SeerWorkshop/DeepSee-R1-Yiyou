 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int k319Kills     = 990169100;    
constexpr int k319Counted   = 990169150;    
constexpr int k310Streak    = 990169200;    
constexpr int k319Audit     = 990169300;    

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

int owner_of(BattleContext* ctx, const EffectArgs& args) {
    return resolve_owner_from_args(ctx, args);
}

 

 
EffectResult k12_319_enter(BattleContext* ctx, const EffectArgs& args) {
    const int owner = owner_of(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 319);
    const int base = db_at(row, 0, 5);
    const int step = db_at(row, 1, 10);
    {
        const int side = owner;
        ctx->register_damage_effect(
            DamagePhase::AMP, side, DamageEffectCategory::AMP,
            [side, base, step](BattleContext* c, int bucket_owner) {
                if (bucket_owner != side) {
                    return;
                }
                const auto it =
                    c->plugin_storage.find(static_cast<unsigned long long>(k319Kills +
                                                                               side));
                const int kills =
                    it == c->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
                const int pct = base + step * kills;
                if (pct <= 0) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != side || !d.isRed || d.final <= 0) {
                    return;
                }
                const unsigned long long wkey =
                    static_cast<unsigned long long>(k319Audit + c->roundCount);
                c->plugin_storage[wkey] = pct;
                d.addPct += pct;
                d.final = d.final * (100 + pct) / 100;
            });
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, side, DamageEffectCategory::MITIGATE,
            [side, base, step](BattleContext* c, int bucket_owner) {
                if (bucket_owner != side) {
                    return;
                }
                const auto it =
                    c->plugin_storage.find(static_cast<unsigned long long>(k319Kills +
                                                                               side));
                const int kills =
                    it == c->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
                const int pct = base + step * kills;
                if (pct <= 0) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != side || !d.isRed || d.final <= 0) {
                    return;
                }
                d.reduce_general(pct);
            });
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult k12_319_after_defeated(BattleContext* ctx, const EffectArgs& args) {
    const int owner = owner_of(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 319)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const int slot = ctx->on_stage[opp];
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto counted_key = static_cast<unsigned long long>(k319Counted + opp * 8 + slot);
    if (ctx->seerRobot[opp].elfPets[slot].hp > 0) {
        ctx->plugin_storage.erase(counted_key);    
        return EffectResult::kOk;
    }
    if (ctx->last_damage_actor[opp][slot] != owner) {
        return EffectResult::kOk;    
    }
    if (ctx->plugin_storage.count(counted_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[counted_key] = 1;
    const auto key = static_cast<unsigned long long>(k319Kills + owner);
    const auto it = ctx->plugin_storage.find(key);
    const int cur = it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
    ctx->plugin_storage[key] = cur + 1;
    return EffectResult::kOk;
}

 

 
 
 
EffectResult k12_310_rc(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 310)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const auto key = static_cast<unsigned long long>(k310Streak + owner);
    const auto it = ctx->plugin_storage.find(key);
    int streak = it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
    const bool opp_first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2
        ? opp == 1
        : opp == 0;
    if (ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_1) {
        streak = (owner == 0) ? streak + 1 : 0;
    } else if (ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2) {
        streak = (opp == 1) ? streak + 1 : 0;
    } else {
        streak = 0;
    }
    ctx->plugin_storage[key] = streak;
    return EffectResult::kOk;
}

 
EffectResult k12_310_fmr(BattleContext* ctx, const EffectArgs& args) {
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 310)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 310);
    const int threshold = db_at(row, 0, 2);
    const int chance = db_at(row, 1, 50);
    const auto key = static_cast<unsigned long long>(k310Streak + owner);
    const auto it = ctx->plugin_storage.find(key);
    int streak = it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
    if (streak < threshold || streak <= 0) {
        return EffectResult::kOk;
    }
    if (roll_soul_percent(*ctx, 310, 0, owner, opp, chance)) {
        (void)g_core->seal_skill(ctx, owner, opp,  310,
                                  true,  true,
                                  1,  1,
                                  false,  -1,
                                 EffectScope::ON_STAGE,  true,
                                  100,  false);
        streak = 0;    
    }
    ctx->plugin_storage[key] = streak;
    return EffectResult::kOk;
}

 

 
EffectResult k12_762_enter(BattleContext* ctx, const EffectArgs& args) {
    const int owner = owner_of(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 762);
    const int amp_pct = db_at(row, 0, 49);
    const int reduce_pct = db_at(row, 1, 49);
    {
        const int side = owner;
        ctx->register_damage_effect(
            DamagePhase::AMP, side, DamageEffectCategory::AMP,
            [side, amp_pct](BattleContext* c, int bucket_owner) {
                if (bucket_owner != side) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != side || !d.isRed || d.final <= 0) {
                    return;
                }
                if (c->getPet(side).hp <= c->getPet(1 - side).hp) {
                    return;    
                }
                d.addPct += amp_pct;
                d.final = d.final * (100 + amp_pct) / 100;
            });
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, side, DamageEffectCategory::MITIGATE,
            [side, reduce_pct](BattleContext* c, int bucket_owner) {
                if (bucket_owner != side) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != side || !d.isRed || d.final <= 0) {
                    return;
                }
                if (c->getPet(side).hp >= c->getPet(1 - side).hp) {
                    return;    
                }
                d.reduce_general(reduce_pct);
            });
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(319, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k12_319_enter,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_AFTER_DEFEATED, &k12_319_after_defeated)});
SOUL_PROGRAM(310, {SoulMarkNodeRef(State::BATTLE_ROUND_COMPLETION, &k12_310_rc),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &k12_310_fmr)});
SOUL_PROGRAM(762, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k12_762_enter,
                     false,  false)});
