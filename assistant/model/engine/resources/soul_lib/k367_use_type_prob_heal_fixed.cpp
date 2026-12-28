 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1383;
constexpr int kAttackChanceSite = 0;
constexpr int kAttributeChanceSite = 1;
constexpr int kHitSlot = 5;    

 
struct K367Runtime {
    int attack_fail_round = -1;    
    int attr_fail_round = -1;      
};

K367Runtime& k367_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K367Runtime{};
    }
    return std::any_cast<K367Runtime&>(storage[kMarkId]);
}

 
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

 
 
bool mirrored_mapping(const HostRow& row) {
    return row.monster_id == 4945;
}

 
bool executed_this_round(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->skill_use_seq[owner] > ctx->ws.skill_use_seq_round_start[owner];
}

bool executed_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

 
void write_reduce_slot(BattleContext* ctx, int owner, int reduce_pct) {
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = reduce_pct;
            return;
        }
    }
}

 
EffectResult k367_1383_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);

     
    const int hit_drop = db_at(row, 0, 0);
    if (hit_drop > 0 && g_core && g_core->stat_change) {
        (void)g_core->stat_change(ctx, opp, kHitSlot, -hit_drop);
    }

     
    const K367Runtime& rt = k367_runtime(ctx, owner);
    const bool mirrored = mirrored_mapping(row);
    if (rt.attack_fail_round >= 0 && rt.attack_fail_round == ctx->roundCount - 1) {
         
        const int comp = db_at(row, 3, 0);
        if (comp > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(comp);
        }
    }
    if (rt.attr_fail_round >= 0 && rt.attr_fail_round == ctx->roundCount - 1) {
         
        const int comp = db_at(row, 6, 0);
        if (comp > 0) {
            write_reduce_slot(ctx, owner, comp);
        }
    }
    (void)mirrored;    
    return EffectResult::kOk;
}

 
EffectResult k367_1383_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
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
    if (!executed_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const bool attack_used = executed_is_attack(ctx, owner);
    const int opp = 1 - owner;
    const bool mirrored = mirrored_mapping(row);

    K367Runtime& rt = k367_runtime(ctx, owner);
     
    if (attack_used) {
        const int prob = db_at(row, 1, 50);
        const int amount = db_at(row, 2, 0);
        const int recipient = mirrored ? opp : owner;
        if (roll_soul_percent(*ctx, kMarkId, kAttackChanceSite, owner, recipient, prob)) {
            if (mirrored) {
                 
                if (amount > 0 && g_core && g_core->deal_pink_damage &&
                    ctx->getPet(opp).hp > 0) {
                    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
                }
            } else {
                 
                if (amount > 0 && g_core && g_core->heal_amount) {
                    (void)g_core->heal_amount(ctx, owner, amount);
                }
            }
        } else {
            rt.attack_fail_round = ctx->roundCount;
        }
    } else {
        const int prob = db_at(row, 4, 50);
        const int amount = db_at(row, 5, 0);
        const int recipient = mirrored ? owner : opp;
        if (roll_soul_percent(*ctx, kMarkId, kAttributeChanceSite, owner, recipient, prob)) {
            if (mirrored) {
                 
                if (amount > 0 && g_core && g_core->heal_amount) {
                    (void)g_core->heal_amount(ctx, owner, amount);
                }
            } else {
                 
                if (amount > 0 && g_core && g_core->deal_pink_damage &&
                    ctx->getPet(opp).hp > 0) {
                    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
                }
            }
        } else {
            rt.attr_fail_round = ctx->roundCount;
        }
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k367_1383_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k367_1383_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
