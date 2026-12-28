 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 844;
constexpr int kWiredKeyBase = 991432000;    

 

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

int def_sum(const ElfPet& pet) {
    return pet.numericalBase[NumericalPropertyIndex::DEFENSE]
         + pet.numericalBase[NumericalPropertyIndex::SPECIAL_DEFENSE];
}

 

EffectResult soulmark_844_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int attach_pct = db_at(row, 0, -1);
    const int heal_pct = db_at(row, 1, -1);
    if (attach_pct <= 0 && heal_pct <= 0) {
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
        [owner, attach_pct, heal_pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.amount <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            const int opp = 1 - owner;
            const ElfPet& foe = wctx->getPet(opp);
            const ElfPet& self = wctx->getPet(owner);
            if (foe.hp <= 0 || self.hp <= 0) {
                return;
            }
            if (attach_pct > 0 && g_core && g_core->deal_pink_damage) {
                const int amount = def_sum(foe) * attach_pct / 100;
                if (amount > 0) {
                    (void)g_core->deal_pink_damage(wctx, opp, amount,
                                                   DamageKind::FIXED, owner);
                }
            }
            if (heal_pct > 0 && g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(wctx, owner, def_sum(self) * heal_pct / 100);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(844, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_844_arm,
                     false,  true)});
