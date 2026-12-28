 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

bool armed_once(BattleContext* ctx, int owner, int key) {
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_221_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 221)) {
        return EffectResult::kOk;
    }
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         1,  0,
                         true, EffectScope::ON_STAGE,  0,
                         221);
    return EffectResult::kOk;
}

 

EffectResult soulmark_304_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_once(ctx, owner, 304 * 100 + 7)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 304);
    const int pct = db_at(row, 0, 50);
    const int charges = db_at(row, 1, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, pct, charges](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !g_core) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            auto& storage = self.soulmark_storage;
            auto it = storage.find(304 * 100 + 1);
            if (it == storage.end()) {
                it = storage.emplace(304 * 100 + 1, int{0}).first;
            }
            int* used = std::any_cast<int>(&it->second);
            if (!used || *used >= charges) {
                return;
            }
            if (self.hp > 0) {
                return;    
            }
            if (!roll_soul_percent(*wctx, 304, 0, owner, owner, pct)) {
                return;
            }
            *used += 1;
            const int slot = wctx->on_stage[owner];
            if (g_core->revive_pet) {
                g_core->revive_pet(wctx, owner, slot, resolve_pet_max_hp(self));
            }
            if (g_core->clear_stat_boosts) {
                g_core->clear_stat_boosts_as(wctx, owner, owner);
                g_core->clear_stat_boosts(wctx, wctx->opponent(owner));
            }
            if (g_core->clear_stat_drops) {
                g_core->clear_stat_drops(wctx, owner);
                g_core->clear_stat_drops(wctx, wctx->opponent(owner));
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_324_death(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 324)) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->on_stage[owner];
    if (ctx->seerRobot[owner].elfPets[slot].hp > 0) {
        return EffectResult::kOk;
    }
    const int foe = 1 - owner;
    if (ctx->last_damage_actor[owner][slot] != foe) {
        return EffectResult::kOk;
    }
    ElfPet& opp = ctx->seerRobot[foe].elfPets[ctx->on_stage[foe]];
    if (opp.hp > 0) {
        opp.hp = 1;    
    }
    if (g_core && g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts_as(ctx, owner, owner);
        g_core->clear_stat_boosts(ctx, foe);
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_392_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 392)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    if (self.hp <= 0 || opp.hp <= 0) {
        return EffectResult::kOk;
    }
    const int self_max = resolve_pet_max_hp(self);
    if (self_max > 0 && self.hp * 2 < self_max && self.hp < opp.hp) {
        opp.hp = self.hp;    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(221, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_221_enter,
                    false,  true)});
SOUL_PROGRAM(304, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_304_arm,
                    false,  true)});
SOUL_PROGRAM(324, {SoulMarkNodeRef(State::BATTLE_FIRST_MOVER_DEATH, &soulmark_324_death),
                   SoulMarkNodeRef(State::BATTLE_SECOND_MOVER_DEATH, &soulmark_324_death)});
SOUL_PROGRAM(392, {SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_392_round_end)});
