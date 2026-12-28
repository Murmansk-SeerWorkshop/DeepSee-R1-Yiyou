 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1422;
constexpr int kDrainChanceSite = 0;
constexpr int kDropSlotChanceSite = 1;
constexpr int kWiredKeyBase = 991420000;    
constexpr int kLedgerKeyBase = 991421000;   
constexpr int kDrainKeyBase = 991422000;    

 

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

 

EffectResult soulmark_1422_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMark)) {
                return;
            }
            int pct = 0;
            const auto it = c->plugin_storage.find(kLedgerKeyBase + bucket_owner);
            if (it != c->plugin_storage.end()) {
                pct = any_int_or(it->second, 0);
            }
            if (pct <= 0) {
                return;    
            }
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

 

EffectResult soulmark_1422_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int pct_high = db_at(row, 0, -1);
    const int pct_low = db_at(row, 1, -1);
    if (pct_high < 0 || pct_low < 0) {
        return EffectResult::kOk;    
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    int pct = 0;
    if (self.hp > foe.hp) {
        pct = pct_high;
    } else if (self.hp < foe.hp) {
        pct = pct_low;
    }
    ctx->plugin_storage[kLedgerKeyBase + owner] = pct;
    return EffectResult::kOk;
}

 

EffectResult soulmark_1422_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int lo = db_at(row, 2, -1);
    const int hi = db_at(row, 3, -1);
    const int gate = db_at(row, 4, -1);
    const int drop_cnt = db_at(row, 5, -1);
    const int drop_amt = db_at(row, 6, 1);
    if (lo < 0 || hi < lo || gate < 0 || drop_cnt <= 0 || drop_amt <= 0) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(opp);
    if (self.hp <= 0 || foe.hp <= 0) {
        return EffectResult::kOk;    
    }
    const int hp_before = foe.hp;
    const int roll = choose_soul_range(*ctx, kMark, kDrainChanceSite, owner, opp, lo, hi);
    (void)g_core->drain_hp_amount(ctx, owner, opp, roll);
    const int drained = hp_before - ctx->getPet(opp).hp;    
    ctx->plugin_storage[kDrainKeyBase + owner] = drained;   
    if (drained >= gate || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;    
    }
    int picked[6] = {};
    int done = 0;
    int guard = 0;
    while (done < drop_cnt && guard < 100) {
        ++guard;
        const int slot = choose_soul_range(*ctx, kMark, kDropSlotChanceSite, owner, opp, 0, 5);
        if (picked[slot]) {
            continue;
        }
        picked[slot] = 1;
        ++done;
        (void)g_core->stat_drop(ctx, opp, slot, drop_amt, owner);
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(1422, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1422_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1422_round_start,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1422_round_end,
                     false,  false)});
