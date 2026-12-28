 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k983BequestCounts = 990188001;    
constexpr int k983BequestPct = 990188003;       
constexpr int k983Wired = 990188005;            
constexpr int k983ArmedEpoch = 990188007;       

int stor_int(BattleContext* ctx, int key) {
    auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

void stor_set(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = int{value};
}

 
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult soulmark_983_death(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 983)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    if (ctx->seerRobot[owner].elfPets[slot].hp > 0) {
        return EffectResult::kOk;    
    }
     
     
     
    const int epoch = ctx->pipeline_valid_id[owner];
    if (stor_int(ctx, k983ArmedEpoch + owner) == epoch) {
        return EffectResult::kOk;
    }
    stor_set(ctx, k983ArmedEpoch + owner, epoch);
    const int foe = 1 - owner;
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, foe);
    }
    const HostRow row = host_row(ctx, args, 983);
    const int counts = db_at(row, 0, 0);
    const int pct = db_at(row, 1, 50);
    if (counts <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    stor_set(ctx, k983BequestCounts + owner, counts);
    stor_set(ctx, k983BequestPct + owner, pct);
    if (stor_int(ctx, k983Wired + owner) == 0) {
        stor_set(ctx, k983Wired + owner, 1);
        ctx->register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                int remain = stor_int(c, k983BequestCounts + owner);
                if (remain <= 0) {
                    return;    
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != owner || !d.isRed || d.isDirect || d.final <= 0) {
                    return;    
                }
                const int pct2 = stor_int(c, k983BequestPct + owner);
                if (pct2 <= 0) {
                    return;
                }
                d.reduce_general(pct2);
                stor_set(c, k983BequestCounts + owner, remain - 1);
            });
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(983, {SoulMarkNodeRef(State::BATTLE_FIRST_MOVER_DEATH,
                                   &soulmark_983_death,
                                    false,  false, SoulScope::STAGE,
                                    true),
                   SoulMarkNodeRef(State::BATTLE_SECOND_MOVER_DEATH,
                                   &soulmark_983_death,
                                    false,  false, SoulScope::STAGE,
                                    true)});
