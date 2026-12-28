 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 369;
constexpr int kDenomFallback = 3;     
constexpr int kAmpFallback = 20;      
constexpr int kWiredKeyBase = 990262000;    

 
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

 
EffectResult k262_369_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired_key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);

    const HostRow row = host_row(ctx, a, kMarkId);
    const int denom = db_at(row, 0, kDenomFallback);
    const int amp = db_at(row, 1, kAmpFallback);
    if (denom <= 0 || amp <= 0) {
        return EffectResult::kOk;
    }

    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, denom, amp](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (!d.isRed || d.final <= 0) {
                return;
            }
            const int opp = c->opponent(owner);
            if (d.attackerId == owner) {
                 
                if (c->is_second_mover(owner)) {
                    return;    
                }
                d.final = d.final * (100 + amp) / 100;
                return;
            }
            if (d.attackerId == opp) {
                 
                if (!c->is_second_mover(owner)) {
                    return;    
                }
                ElfPet& foe = c->getPet(opp);
                if (foe.hp <= 0) {
                    return;
                }
                const int grind = resolve_pet_max_hp(foe) / denom;
                if (grind <= 0) {
                    return;
                }
                if (g_core && g_core->deal_pink_damage) {
                    (void)g_core->deal_pink_damage(c, opp, grind, DamageKind::FIXED, owner);
                }
                return;
            }
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k262_369_arm,
                         false,  true, SoulScope::STAGE,
                         true)});
