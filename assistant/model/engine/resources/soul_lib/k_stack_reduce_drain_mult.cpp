 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1059 = 1059;
constexpr int kMark1060 = 1060;
constexpr int kCounter1059 = 990105900;    
constexpr int kPartySize = 6;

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

int alive_count(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < kPartySize; ++i) {
        if (ctx->seerRobot[side].elfPets[i].hp > 0) {
            ++n;
        }
    }
    return n;
}

void add_reduce_slot(BattleContext* ctx, int owner, int pct) {
    if (pct <= 0) {
        return;
    }
    int (&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            return;
        }
    }
}

void add_extra_mul_slot(BattleContext* ctx, int owner, int pct) {
    if (pct <= 0) {
        return;
    }
    int (&slots)[4] = ctx->ws.damage_add_extra_mul[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            return;
        }
    }
}

 
 
int flow_mover(BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    if (ctx->currentState == State::BATTLE_FIRST_SKILL_EFFECT
        || ctx->currentState == State::BATTLE_FIRST_BEFORE_SKILL_HIT
        || ctx->currentState == State::BATTLE_FIRST_ACTION_END) {
        return ctx->is_second_mover(0) ? 1 : 0;
    }
    if (ctx->currentState == State::BATTLE_SECOND_SKILL_EFFECT
        || ctx->currentState == State::BATTLE_SECOND_BEFORE_SKILL_HIT
        || ctx->currentState == State::BATTLE_SECOND_ACTION_END) {
        if (ctx->is_second_mover(0) == ctx->is_second_mover(1)) {
            return -1;
        }
        return ctx->is_second_mover(0) ? 0 : 1;
    }
    return -1;
}

 
EffectResult k351_1059_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark1059)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, owner, kMark1059);
    const int start = db_at(row, 0, 35);
    const int step = db_at(row, 1, 15);
    const int cap = db_at(row, 2, 65);
     
    int n = any_int_or(self.on_stage_storage[kCounter1059], 0);
    ++n;
    self.on_stage_storage[kCounter1059] = n;
    int reduce = start + step * (n - 1);
    if (cap > 0 && reduce > cap) {
        reduce = cap;
    }
    add_reduce_slot(ctx, owner, reduce);
    return EffectResult::kOk;
}

EffectResult k351_1059_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = 990590000 + owner;    
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->heal_amount || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1059)) {
                return;
            }
            const HostRow row = host_row(c, owner, kMark1059);
            const int pct = d.isCrit ? db_at(row, 4, 100) : db_at(row, 3, 50);
            if (pct <= 0) {
                return;
            }
            (void)g_core->heal_amount(c, owner, d.final * pct / 100);
        });
    return EffectResult::kOk;
}

 
EffectResult k351_1060_pre_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark1060)) {
        return EffectResult::kOk;
    }
    if (flow_mover(ctx) != owner) {
        return EffectResult::kOk;    
    }
    if (ctx->ws.skill_type_view[owner]
        == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, owner, kMark1060);
    const int base = db_at(row, 0, 15);
    const int mult = db_at(row, 1, 5);
    const int per_foe = db_at(row, 2, 4);
    if (mult <= 1) {
        return EffectResult::kOk;
    }
    int chance = base + per_foe * alive_count(ctx, ctx->opponent(owner));
    if (chance > 100) {
        chance = 100;
    }
    if (chance <= 0 || !roll_soul_percent(*ctx, kMark1060, 0, owner, ctx->opponent(owner), chance)) {
        return EffectResult::kOk;
    }
    add_extra_mul_slot(ctx, owner, (mult - 1) * 100);
    return EffectResult::kOk;
}

EffectResult k351_1060_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark1060)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, owner, kMark1060);
    const int base = db_at(row, 3, 50);
    const int per_ally = db_at(row, 4, 50);
    int amount = base + per_ally * alive_count(ctx, owner);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, amount);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMark1059,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k351_1059_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k351_1059_arm,
                         false,  true, SoulScope::STAGE,
                         false)});

SOUL_PROGRAM(kMark1060,
             {SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &k351_1060_pre_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &k351_1060_pre_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k351_1060_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
