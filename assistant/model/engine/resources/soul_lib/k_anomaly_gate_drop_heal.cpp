 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/skills.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 856;
constexpr int kWiredBase = 990373000;    
constexpr int kGateFlagBase = 990373500;   

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = kWiredBase + kMarkId * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
EffectResult k856_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int reduce_pct = db_at(row, 2, 0);
    if (reduce_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, reduce_pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner != owner || d.defenderId != bucket_owner || !d.isRed
                || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            auto it = c->plugin_storage.find(kGateFlagBase + owner);
            if (it == c->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
                return;    
            }
            d.reduce_extra(reduce_pct);
        });
    return EffectResult::kOk;
}

 
EffectResult k856_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int drop_count = db_at(row, 0, 0);
    const int drop_amount = db_at(row, 1, 0);
    const int heal_pct = db_at(row, 3, 0);
    const int opp = 1 - owner;

     
    if (heal_pct > 0 && g_core->heal_amount) {
        ElfPet& self = ctx->getPet(owner);
        if (self.hp > 0) {
            const int max_hp = resolve_pet_max_hp(self);
            const int heal = (max_hp - self.hp) * heal_pct / 100;
            if (heal > 0) {
                (void)g_core->heal_amount(ctx, owner, heal);
            }
        }
    }

     
    const bool gate_on = ctx->has_any_active_abnormal_status(owner);
    ctx->plugin_storage[kGateFlagBase + owner] = gate_on ? 1 : 0;

     
    if (gate_on && drop_count > 0 && drop_amount > 0 && g_core->stat_drop) {
        int picked[6] = {};
        int done = 0;
        int guard = 0;
        while (done < drop_count && guard < 100) {
            ++guard;
            const int slot = choose_soul_range(*ctx, kMarkId, 0, owner, opp, 0, 5);
            if (picked[slot]) {
                continue;
            }
            picked[slot] = 1;
            ++done;
            (void)g_core->stat_drop(ctx, opp, slot, drop_amount, owner);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k856_roll_power(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5
        || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(self);
    const int pct = (max_hp - self.hp) * 100 / max_hp;    
    if (pct <= 0 || !roll_soul_percent(*ctx, kMarkId, 1, owner, 1 - owner, pct)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k856_arm,
                              false,  true, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_ROUND_START, &k856_round_start,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k856_roll_power,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k856_roll_power,
                              false,  false, SoulScope::STAGE,
                              true)});
