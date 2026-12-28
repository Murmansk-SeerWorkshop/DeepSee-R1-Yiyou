 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1618;
constexpr int kLedgerBase = 990161800;    
constexpr int kStampBase = 990161801;     
constexpr int kUntilBase = 990161802;     
constexpr int kWiredBase = 990161830;     

int stor_get(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
}

void stor_set(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
EffectResult k387_first_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ElfPet& foe = ctx->getPet(opp);
    ElfPet& host = ctx->getPet(owner);
    if (foe.hp <= 0 || host.hp <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int denom = db.size() > 0 ? db[0] : 3;
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    (void)absorb_hp::take(ctx, owner, opp, resolve_pet_max_hp(foe) / denom, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

 
EffectResult k387_second_heal_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ElfPet& foe = ctx->getPet(opp);
    ElfPet& host = ctx->getPet(owner);
    if (host.hp <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int denom = db.size() > 1 ? db[1] : 3;
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    const int heal = resolve_pet_max_hp(host) / denom;
    if (heal <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, heal);
    if (foe.hp > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, heal, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult k387_round_end_convert(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int shield_rate = db.size() > 2 ? db[2] : 50;
    const int shield_cap = db.size() > 3 ? db[3] : 400;
    const int stamp_rate = db.size() > 4 ? db[4] : 50;
    const int stamp_cap = db.size() > 5 ? db[5] : 400;
    const int ledger = stor_get(ctx, kLedgerBase + owner);
    if (ledger <= 0) {
        return EffectResult::kOk;
    }
    if (shield_rate > 0) {
        const int shield = std::min(shield_cap, ledger * shield_rate / 100);
        if (shield > 0) {
            ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority, shield,
                                                 kMarkId,  0);
        }
    }
    if (stamp_rate > 0) {
        const int stamp = std::min(stamp_cap, ledger * stamp_rate / 100);
        if (stamp > 0) {
            stor_set(ctx, kStampBase + owner, stamp);
            stor_set(ctx, kUntilBase + owner, ctx->roundCount + 1);
        }
    }
    stor_set(ctx, kLedgerBase + owner, 0);    
    return EffectResult::kOk;
}

 
EffectResult k387_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired = kWiredBase + owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired, 1);

    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (!d.isRed || d.final <= 0) {
                return;
            }
            const int opp = c->opponent(owner);
            if (d.attackerId == opp) {
                 
                stor_set(c, kLedgerBase + owner, stor_get(c, kLedgerBase + owner) + d.final);
                return;
            }
            if (d.attackerId == owner) {
                 
                const int stamp = stor_get(c, kStampBase + owner);
                const int until = stor_get(c, kUntilBase + owner);
                if (stamp > 0 && until >= c->roundCount) {
                    if (g_core && g_core->deal_pink_damage) {
                        (void)g_core->deal_pink_damage(c, opp, stamp,
                                                       DamageKind::PERCENT_VALUE, owner);
                    }
                    stor_set(c, kStampBase + owner, 0);
                }
                return;
            }
        });
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &k387_first_drain),
              SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &k387_second_heal_amp),
              SoulMarkNodeRef{State::BATTLE_ROUND_END, &k387_round_end_convert,
                               false,  false, SoulScope::STAGE,
                               true},
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k387_arm,
                         false,  true, SoulScope::STAGE,
                         true)});
