 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark941 = 941;
constexpr int kMark951 = 951;
constexpr int kAllStatCount = 6;    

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

 
EffectResult k349_941_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark941)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, owner, kMark941);
    const int amount = db_at(row, 0, 250);
    if (amount > 0) {
        self.shield_bank_.add(ShieldBank::kSoulShieldPriority, amount,
                               kMark941,  0);
    }
    return EffectResult::kOk;
}

EffectResult k349_941_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark941)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const int opp = ctx->opponent(owner);
    if (self.hp <= 0 || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    if (self.shield_bank_.total() <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, owner, kMark941);
    const int drop = db_at(row, 1, 1);    
    if (drop <= 0) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < kAllStatCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, drop, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult k349_951_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark951)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(ctx->opponent(owner));
    if (self.hp <= 0 || foe.hp <= 0 || self.hp <= foe.hp) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, owner, kMark951);
    const int up = db_at(row, 0, 1);    
    if (up <= 0) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < kAllStatCount; ++i) {
        (void)g_core->stat_change(ctx, owner, i, up);
    }
    return EffectResult::kOk;
}

EffectResult k349_951_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark951)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const int opp = ctx->opponent(owner);
    if (self.hp <= 0 || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, owner, kMark951);
    const int amount = db_at(row, 1, 200);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, amount);
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMark941,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k349_941_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_END, &k349_941_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(kMark951,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k349_951_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k349_951_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
