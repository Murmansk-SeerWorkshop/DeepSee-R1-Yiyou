 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1636;
constexpr int kShieldSource = 1636;         
constexpr int kWiredKeyBase = 990388000;    

 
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

 
EffectResult k388_1636_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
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
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;    
            }
            const int slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (slot < 0 || slot > 5) {
                return;
            }
            const auto& db =
                c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            const int heal_rate = db.size() > 3 ? db[3] : 50;
            const int shield = c->getPet(owner).shield_bank_.total();
            if (heal_rate <= 0 || shield <= 0) {
                return;    
            }
            (void)g_core->heal_amount(c, owner, shield * heal_rate / 100);
        });
    return EffectResult::kOk;
}

 
EffectResult k388_1636_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int rate_base = db_at(row, 0, 100);
    const int rate_up = db_at(row, 1, rate_base);
    const int cap = db_at(row, 2, 600);
    const ElfPet& foe =
        ctx->seerRobot[1 - owner].elfPets[ctx->on_stage[1 - owner]];
     
    const int rate = (self.hp < foe.hp) ? std::max(rate_base, rate_up) : rate_base;
    const int max_hp = resolve_pet_max_hp(self);
    const int lost = max_hp - self.hp;
    if (lost <= 0) {
        return EffectResult::kOk;    
    }
    int amount = lost * rate / 100;
    if (cap > 0) {
        amount = std::min(amount, cap);
    }
    if (amount <= 0) {
        return EffectResult::kOk;
    }
     
    auto& bank = self.shield_bank_;
    bank.refresh_source(kShieldSource, amount);
    if (bank.quantity_of(kShieldSource) <= 0) {
        bank.add(ShieldBank::kSoulShieldPriority, amount, kShieldSource,
                  0);
    }
    return EffectResult::kOk;
}

 
EffectResult k388_1636_on_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    if (ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pink_rate = db_at(row, 4, 50);
    const int shield = ctx->getPet(owner).shield_bank_.total();
    if (pink_rate <= 0 || shield <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->deal_pink_damage(ctx, 1 - owner, shield * pink_rate / 100,
                                   DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k388_1636_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k388_1636_round_end,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &k388_1636_on_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &k388_1636_on_hit,
                         false,  false, SoulScope::STAGE,
                         true)});
