 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <effects/pink_damage_pipeline.h>

namespace {

 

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
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
 
 
 
 
struct EpochGuard {
    int armed_epoch = -1;
};

bool already_armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    if (!pet.soulmark_storage.count(storage_key)) {
        pet.soulmark_storage[storage_key] = EpochGuard{};
    }
    EpochGuard& guard = std::any_cast<EpochGuard&>(pet.soulmark_storage[storage_key]);
    if (guard.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    guard.armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

 
int row_pct(const HostRow& row, int db_idx,
            std::initializer_list<std::pair<int, int>> monster_table) {
    const int from_db = db_at(row, db_idx, -1);
    if (from_db >= 0) {
        return from_db;
    }
    for (const auto& [monster, pct] : monster_table) {
        if (row.monster_id == monster) {
            return pct;
        }
    }
    return -1;
}

 
 

 

void arm_percent_mitigate(BattleContext* ctx, const EffectArgs& args, int mark_id,
                          int db_idx,
                          std::initializer_list<std::pair<int, int>> monster_table,
                          bool include_pink) {
    if (!ctx) {
        return;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return;
    }
    if (already_armed_this_epoch(ctx, owner, mark_id * 100 + 9)) {
        return;    
    }
    const HostRow row = host_row(ctx, args, mark_id);
    const int pct = row_pct(row, db_idx, monster_table);
    if (pct <= 0) {
        return;    
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [mark_id, pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, mark_id)) {
                return;
            }
            d.reduce_general(pct);
        });
    if (include_pink) {
         
        ctx->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [mark_id, pct](BattleContext* c, int bucket_owner) {
                PinkDamageResolved& p = c->resolvedPink;
                if (p.target != bucket_owner || p.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, mark_id)) {
                    return;
                }
                p.final = p.final * (100 - pct) / 100;
            });
    }
}

 

EffectResult soulmark_3_mitigate(BattleContext* ctx, const EffectArgs& args) {
    arm_percent_mitigate(ctx, args, 3, 0, {{2418, 10}, {2419, 10}, {2438, 15}}, false);
    return EffectResult::kOk;
}

EffectResult soulmark_254_mitigate(BattleContext* ctx, const EffectArgs& args) {
    arm_percent_mitigate(ctx, args, 254, 0, {{2326, 5}, {2327, 5}}, true);
    return EffectResult::kOk;
}

EffectResult soulmark_260_mitigate(BattleContext* ctx, const EffectArgs& args) {
     
    arm_percent_mitigate(ctx, args, 260, 0, {{2424, 10}}, false);
    return EffectResult::kOk;
}

EffectResult soulmark_280_mitigate(BattleContext* ctx, const EffectArgs& args) {
     
    arm_percent_mitigate(ctx, args, 280, 0, {{3077, 30}, {2508, 15}}, false);
    return EffectResult::kOk;
}

EffectResult soulmark_317_mitigate(BattleContext* ctx, const EffectArgs& args) {
    arm_percent_mitigate(ctx, args, 317, 1, {{2638, 10}, {2710, 25}}, false);
    return EffectResult::kOk;
}

 
 
 

EffectResult soulmark_150_crit_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (already_armed_this_epoch(ctx, owner, 150 * 100 + 9)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, 150);
    int permille = db_at(row, 0, -1);
    if (permille < 0) {
        permille = (row.monster_id == 2468) ? 500 : -1;
    }
    if (permille < 0) {
        return EffectResult::kOk;
    }
    const int pct = permille / 10;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
             
            if (d.defenderId != bucket_owner || !d.isRed || !d.isCrit || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 150)) {
                return;
            }
            if (!roll_soul_percent(*c, 150, 0, bucket_owner, bucket_owner, pct)) {
                return;
            }
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
        });
    return EffectResult::kOk;
}

 
 
 
 

struct ZhanYueRuntime {
    int armed_epoch = -1;           
    bool took_damage_this_round = false;
    bool reduce_this_round = false;
    bool saw_full_round = false;    
    bool watchers_armed = false;    
};

ZhanYueRuntime& zhanyue_runtime(BattleContext* ctx, int owner) {
    ElfPet& pet = ctx->getPet(owner);
    constexpr int kSlotKey = 329 * 100 + 1;
    if (!pet.soulmark_storage.count(kSlotKey)) {
        pet.soulmark_storage[kSlotKey] = ZhanYueRuntime{};
    }
    return std::any_cast<ZhanYueRuntime&>(pet.soulmark_storage[kSlotKey]);
}

EffectResult soulmark_329_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 329);
    const int amount = db_at(row, 1, 100);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ZhanYueRuntime& rt = zhanyue_runtime(ctx, owner);
    if (rt.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return EffectResult::kOk;    
    }
    rt.armed_epoch = ctx->pipeline_valid_id[owner];
    rt.took_damage_this_round = false;    
    rt.reduce_this_round = false;         

    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [amount](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 329)) {
                return;
            }
            ZhanYueRuntime& rt2 = zhanyue_runtime(c, bucket_owner);
            if (rt2.reduce_this_round && d.final > 0) {
                d.final = std::max(0, d.final - amount);
            }
        });

     
    if (rt.watchers_armed) {
        return EffectResult::kOk;
    }
    rt.watchers_armed = true;
    auto record_damage = [owner](BattleContext* wctx, const BattleEvent& ev) {
        if (ev.target != owner) {
            return;
        }
        if (!onstage_has_soul_mark(wctx, owner, 329)) {
            return;
        }
        zhanyue_runtime(wctx, owner).took_damage_this_round = true;
    };
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
                                         0,  false, record_damage,
                                        WatcherScope::TEAM);
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_PINK_DAMAGE, owner,
                                        ctx->roundCount,  0,  false,
                                        record_damage, WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_329_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 329)) {
        return EffectResult::kOk;
    }
    ZhanYueRuntime& rt = zhanyue_runtime(ctx, owner);
    rt.reduce_this_round = rt.saw_full_round && !rt.took_damage_this_round;
    rt.saw_full_round = true;
    rt.took_damage_this_round = false;
    return EffectResult::kOk;
}

 
 
 

EffectResult soulmark_337_flat(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (already_armed_this_epoch(ctx, owner, 337 * 100 + 9)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, 337);
    const int status_id = db_at(row, 1, static_cast<int>(AbnormalStatusId::Frostbite));
    const int amount = db_at(row, 2, 100);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [status_id, amount](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 337)) {
                return;
            }
             
             
            if (c->roundCount >= c->abnormal_status_end_round[1 - bucket_owner][status_id]) {
                return;
            }
            d.final = std::max(0, d.final - amount);
        });
    return EffectResult::kOk;
}

 
 
 
 
 
 

struct LockRuntime {
    int armed_epoch = -1;             
    bool round_cap_active = false;    
    bool drain_watcher_armed = false;    
};

LockRuntime& lock_runtime(BattleContext* ctx, int owner) {
    ElfPet& pet = ctx->getPet(owner);
    constexpr int kSlotKey = 766 * 100 + 1;
    if (!pet.soulmark_storage.count(kSlotKey)) {
        pet.soulmark_storage[kSlotKey] = LockRuntime{};
    }
    return std::any_cast<LockRuntime&>(pet.soulmark_storage[kSlotKey]);
}

EffectResult soulmark_766_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    LockRuntime& lrt = lock_runtime(ctx, owner);
    if (lrt.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return EffectResult::kOk;    
    }
    lrt.armed_epoch = ctx->pipeline_valid_id[owner];
    const HostRow row = host_row(ctx, args, 766);
    const int cap = db_at(row, 0, 260);
    const bool round_start_cond = (row.monster_id == 4836);    
    const int drain_pct_min = db_at(row, 3, 50);
    const int drain_pct_max = db_at(row, 2, 100);

    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [cap, round_start_cond](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
             
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= cap) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 766)) {
                return;
            }
            if (d.attackerId >= 0 && d.attackerId <= 1
                && c->ws.attack_credential[d.attackerId].ignore_damage_limit) {
                return;    
            }
            bool active = false;
            if (round_start_cond) {
                active = lock_runtime(c, bucket_owner).round_cap_active;
            } else {
                 
                const ElfPet& self = c->getPet(bucket_owner);
                const ElfPet& foe = c->getPet(1 - bucket_owner);
                active = self.hp > 0 && self.hp < foe.hp;
            }
            if (active) {
                d.final = cap;
            }
        });

     
    if (round_start_cond) {
        return EffectResult::kOk;
    }
    if (lrt.drain_watcher_armed) {
        return EffectResult::kOk;
    }
    lrt.drain_watcher_armed = true;
    const int foe_side = 1 - owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, foe_side, drain_pct_min, drain_pct_max](BattleContext* wctx,
                                                        const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.target != foe_side) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 766)) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            const int raw = wctx->ws.raw_attack_damage[owner];
            if (raw <= 0) {
                return;
            }
            const ElfPet& foe = wctx->getPet(ev.target);
            if (foe.hp <= 0) {
                return;
            }
            const int foe_max = resolve_pet_max_hp(foe);
             
            const int pct = foe_max > 0
                ? drain_pct_min + (drain_pct_max - drain_pct_min) * foe.hp / foe_max
                : drain_pct_min;
            const int amount = raw * pct / 100;
            if (amount > 0 && g_core && g_core->deal_pink_damage) {
                g_core->deal_pink_damage(wctx, ev.target, amount, DamageKind::FIXED, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_766_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 766)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 766);
    if (row.monster_id != 4836) {
        return EffectResult::kOk;    
    }
    LockRuntime& rt = lock_runtime(ctx, owner);
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    rt.round_cap_active = self.hp > 0 && self.hp < foe.hp;
    return EffectResult::kOk;
}

 
 
 
 
EffectResult soulmark_280_dodge_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 280)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 280);
    const int pct = db_at(row, 1, -1);    
    if (pct > 0) {
        ctx->ws.dodge_rate[owner] = pct / 100.0f;
    }
    return EffectResult::kOk;
}

EffectResult soulmark_260_dodge_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 260)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 260);
     
    const int pct = row.monster_id == 2425 ? 10 : -1;
    if (pct > 0) {
        ctx->ws.dodge_rate[owner] = pct / 100.0f;
    }
    return EffectResult::kOk;
}

}   

 
 
 
 
SOUL_PROGRAM(3, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_3_mitigate,
                   false,  true)});
SOUL_PROGRAM(150, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_150_crit_immune,
                     false,  true)});
SOUL_PROGRAM(254, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_254_mitigate,
                     false,  true)});
SOUL_PROGRAM(260, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_260_mitigate,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_260_dodge_round_start)});
SOUL_PROGRAM(280, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_280_mitigate,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_280_dodge_round_start)});
SOUL_PROGRAM(317, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_317_mitigate,
                     false,  true)});
SOUL_PROGRAM(329, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_329_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_329_round_start)});
SOUL_PROGRAM(337, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_337_flat,
                     false,  true)});
SOUL_PROGRAM(766, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_766_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_766_round_start)});
