 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1497;
constexpr int kWiredBase = 990391000;      
constexpr int kHighHpKeyBase = 990391100;  
constexpr int kStampKeyBase = 990391200;   
constexpr int kUntilKeyBase = 990391300;   

 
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

 
EffectResult k391_arm(BattleContext* ctx, const SoulNodeArgs& a) {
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
    const int seal_threshold = db_at(row, 4, 0);
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId) || c->is_boss_challenge) {
                return;
            }
            const int until = flag_of(c, kUntilKeyBase + owner);
            const int stamp = flag_of(c, kStampKeyBase + owner);
            if (stamp > 0 && until > 0 && c->roundCount == until) {
                d.reduce_general(stamp);
            }
        });
    if (seal_threshold > 0) {
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, seal_threshold](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || !g_core || !g_core->seal_skill) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != owner || !d.isRed) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId)
                    || c->is_boss_challenge) {
                    return;
                }
                if (d.base <= seal_threshold) {
                    return;    
                }
                (void)g_core->seal_skill(c,  owner,  1 - owner,
                                          kMarkId,
                                          false,  true,
                                          1,  0,
                                          true,  -1,
                                         EffectScope::ON_STAGE,
                                          false,  100,
                                          false);
            });
    }
    return EffectResult::kOk;
}

 
EffectResult k391_sample(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(a.owner);
    ElfPet& foe = ctx->getPet(1 - a.owner);
    const bool high = self.hp > 0 && self.hp > foe.hp;
    ctx->plugin_storage[kHighHpKeyBase + a.owner] = high ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k391_first_fixed(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int base_amt = db_at(row, 0, 0);
    const int high_amt = db_at(row, 1, 0);
    const int amt = flag_of(ctx, kHighHpKeyBase + owner) == 1 ? high_amt : base_amt;
    if (amt <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, amt, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult k391_second_stamp(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(a.owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int base_pct = db_at(row, 2, 0);
    const int high_pct = db_at(row, 3, 0);
    const int pct = flag_of(ctx, kHighHpKeyBase + a.owner) == 1 ? high_pct : base_pct;
    ctx->plugin_storage[kStampKeyBase + a.owner] = pct;
    ctx->plugin_storage[kUntilKeyBase + a.owner] = ctx->roundCount + 1;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k391_arm,
                              false,  true, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k391_sample,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_ROUND_START, &k391_sample,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k391_first_fixed,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k391_second_stamp,
                              false,  false, SoulScope::STAGE,
                              true)});
