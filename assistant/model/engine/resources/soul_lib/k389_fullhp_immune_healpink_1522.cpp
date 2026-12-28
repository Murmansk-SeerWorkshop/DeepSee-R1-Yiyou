 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1522;
constexpr int kWiredBase = 990389000;       
constexpr int kNotFullKeyBase = 990389100;  
constexpr int kOppAnomKeyBase = 990389200;  

 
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

int flag_of(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
EffectResult k389_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pct = db_at(row, 1, 0);
    if (pct <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int amt = d.final * pct / 100;    
            if (amt <= 0) {
                return;
            }
            if (g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(c, owner, amt);
            }
            if (flag_of(c, kOppAnomKeyBase + owner) == 1 && g_core
                && g_core->deal_pink_damage) {
                (void)g_core->deal_pink_damage(c, 1 - owner, amt,
                                               DamageKind::FIXED, owner);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k389_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    const bool alive = self.hp > 0;
    const int max_hp = alive ? resolve_pet_max_hp(self) : 0;
    const bool full = alive && self.hp >= max_hp;
    if (full) {
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  1,
                             152200,  true,
                            EffectScope::ON_STAGE,  0,
                             kMarkId, ImmunityTier::Modern);
    }
    ctx->plugin_storage[kNotFullKeyBase + owner] = full ? 0 : 1;
    const int opp = 1 - owner;
    ctx->plugin_storage[kOppAnomKeyBase + owner] =
        ctx->has_any_active_abnormal_status(opp) ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k389_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (flag_of(ctx, kNotFullKeyBase + owner) != 1) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int heal_denom = db_at(row, 0, -1);
    if (heal_denom <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, resolve_pet_max_hp(self) / heal_denom);
    const int healed = ctx->ws.last_heal_amount[owner];    
    if (healed > 0 && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, owner, healed, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k389_arm,
                              false,  true, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k389_round_start,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_ROUND_START, &k389_round_start,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k389_round_end,
                              false,  false, SoulScope::STAGE,
                              true)});
