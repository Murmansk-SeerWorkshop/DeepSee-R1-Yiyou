 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1019;
constexpr int kWiredKeyBase = 991444000;    

int atk_panel(const ElfPet& pet) {
    return pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK];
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

 

EffectResult soulmark_1019_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int first_denom = db_at(row, 0, -1);
    const int first_gate = db_at(row, 1, -1);
    const int first_heal_denom = db_at(row, 2, -1);
    const int second_pct = db_at(row, 3, -1);
    const int second_gate = db_at(row, 4, -1);
    const int second_drain_denom = db_at(row, 5, -1);
    if (first_denom <= 0 || first_gate < 0 || first_heal_denom <= 0 || second_pct <= 0
        || second_gate < 0 || second_drain_denom <= 0) {
        return EffectResult::kOk;    
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, first_denom, first_gate, first_heal_denom, second_pct, second_gate,
         second_drain_denom](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.amount <= 0) {
                return;
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            const int opp = 1 - owner;
            const ElfPet& foe = wctx->getPet(opp);
            const ElfPet& self = wctx->getPet(owner);
            if (foe.hp <= 0 || self.hp <= 0) {
                return;
            }
            if (!wctx->is_second_mover(owner)) {
                 
                const int attach = resolve_pet_max_hp(foe) / first_denom;
                if (attach > 0 && g_core && g_core->deal_pink_damage) {
                    (void)g_core->deal_pink_damage(wctx, opp, attach,
                                                   DamageKind::FIXED, owner);
                }
                if (attach > first_gate && g_core && g_core->heal_amount) {
                    (void)g_core->heal_amount(wctx, owner,
                                              resolve_pet_max_hp(self) / first_heal_denom);
                }
                return;
            }
             
            const int attach = atk_panel(self) * second_pct / 100;
            if (attach > 0 && g_core && g_core->deal_pink_damage) {
                (void)g_core->deal_pink_damage(wctx, opp, attach,
                                               DamageKind::FIXED, owner);
            }
            if (attach > second_gate) {
                const int drain = resolve_pet_max_hp(foe) / second_drain_denom;
                (void)absorb_hp::take(wctx, owner, opp, drain, DamageKind::PERCENT_VALUE);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1019, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1019_arm,
                     false,  true)});
