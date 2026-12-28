 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1227;
constexpr int kCritFallback = 50;       
constexpr int kCompCritFallback = 100;  
constexpr int kHealPctFallback = 50;    
constexpr int kHealFloorFallback = 200; 
constexpr int kDrainDivFallback = 4;    

 
struct K372Runtime {
    int crit_fail_round = -1;    
};

K372Runtime& k372_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K372Runtime{};
    }
    return std::any_cast<K372Runtime&>(storage[kMarkId]);
}

 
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

 
bool used_attack_skill(BattleContext* ctx, int owner) {
    if (!ctx || ctx->roundChoice[owner][0] != 1  ) {
        return false;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {
        return false;
    }
    return ctx->getPet(owner).skills[idx].type != SkillType::Attribute;
}

 
EffectResult k372_1227_before_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    if (!used_attack_skill(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    K372Runtime& rt = k372_runtime(ctx, owner);
    const bool comp_active =
        rt.crit_fail_round >= 0 && rt.crit_fail_round == ctx->roundCount - 1;
    const int pct = comp_active ? db_at(row, 2, kCompCritFallback)
                                : db_at(row, 0, kCritFallback);
    if (roll_soul_percent(*ctx, kMarkId, 0, owner, owner, pct)) {
        ctx->ws.must_crit[owner] = true;    
    } else if (!comp_active) {
        rt.crit_fail_round = ctx->roundCount;    
    }
    return EffectResult::kOk;
}

 
EffectResult k372_1227_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K372Runtime& rt = k372_runtime(ctx, owner);
    if (rt.crit_fail_round < 0 || rt.crit_fail_round != ctx->roundCount - 1) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 1;
    return EffectResult::kOk;
}

 
constexpr int kWiredKeyBase = 990372000;    

EffectResult k372_1227_arm_detect(BattleContext* ctx, const SoulNodeArgs& a) {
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
            if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount ||
                !g_core->deal_pink_damage) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int opp = 1 - owner;
             
            int heal_pct = kHealPctFallback;
            int heal_floor = kHealFloorFallback;
            int drain_div = kDrainDivFallback;
            const int slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (slot >= 0 && slot <= 5) {
                const auto& db =
                    c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                if (db.size() > 3) {
                    heal_pct = db[3];
                }
                if (db.size() > 4) {
                    heal_floor = db[4];
                }
                if (db.size() > 5 && db[5] > 0) {
                    drain_div = db[5];
                }
            }
            if (heal_pct <= 0) {
                return;
            }
            const int heal = d.final * heal_pct / 100;    
            if (heal > 0) {
                (void)g_core->heal_amount(c, owner, heal);
            }
            if (heal >= heal_floor) {
                return;    
            }
             
            if (drain_div <= 0) {
                return;
            }
            (void)absorb_hp::take(c, owner, opp, resolve_pet_max_hp(c->getPet(opp)) / drain_div, DamageKind::PERCENT_VALUE);
        });
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k372_1227_arm_detect,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &k372_1227_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &k372_1227_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k372_1227_fmr,
                         false,  false, SoulScope::STAGE,
                         false)});
