 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
int code642_to_slot(int code) {
    switch (code) {
        case 1: return 0;    
        case 2: return 1;    
        case 3: return 2;    
        case 4: return 4;    
        case 5: return 3;    
        case 6: return 5;    
        default: return -1;
    }
}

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

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = 990691000 + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_612_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 612);
    const int threshold = db_at(row, 0, 350);
    const int heal_pct = db_at(row, 1, 100);
    const int def_delta = db_at(row, 2, 1);
    if (watcher_wired(ctx, 612, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, threshold, heal_pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 612)) {
                return;
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
             
            if (wctx->ws.guard_detect_damage[owner] <= threshold) {
                return;
            }
            if (g_core && g_core->heal_amount) {
                const int max_hp = resolve_pet_max_hp(wctx->getPet(owner));
                g_core->heal_amount(wctx, owner, max_hp * heal_pct / 100);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_612_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 612)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 612);
    const int def_delta = db_at(row, 2, 1);
    if (def_delta != 0 && g_core && g_core->stat_change) {
        g_core->stat_change(ctx, owner,  2, def_delta);
        g_core->stat_change(ctx, owner,  3, def_delta);
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_622_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 622)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 622);
    const int count = db_at(row, 0, 1);
     
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),  0,
                         1,  622 * 10,
                         true, EffectScope::ON_STAGE,  0,
                         622);
    if (g_core && g_core->stat_change) {
        for (int i = 0; i < count; ++i) {
            const int slot = choose_soul_range(*ctx, 622, 0, owner, owner, 0, 5);
            g_core->stat_change(ctx, owner, slot, 1);    
        }
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_636_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 636)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 636);
    const int count = db_at(row, 0, 2);
    if (g_core && g_core->stat_change) {
        for (int i = 0; i < count; ++i) {
            const int slot = db_at(row, 1 + i * 2, -1);
            const int delta = db_at(row, 2 + i * 2, 0);
            if (slot >= 0 && slot <= 5 && delta != 0) {
                g_core->stat_change(ctx, owner, slot, delta);
            }
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_636_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 636)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5 || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (!ctx->has_any_active_abnormal_status(1 - owner)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_641_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 641)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 641);
    const int count = db_at(row, 0, 2);
    if (g_core && g_core->stat_change) {
        for (int i = 0; i < count; ++i) {
            const int delta = db_at(row, 1 + i * 2, 0);
            const int slot = db_at(row, 2 + i * 2, -1);
            if (slot >= 0 && slot <= 5 && delta != 0) {
                g_core->stat_change(ctx, owner, slot, delta);
            }
        }
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_642_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 642)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 642);
     
    for (int i = 0; i + 1 < static_cast<int>(row.db->size()); i += 2) {
        const int slot = code642_to_slot((*row.db)[i]);
        const int delta = (*row.db)[i + 1];
        if (slot < 0) {
            break;
        }
        if (delta != 0 && g_core && g_core->stat_change) {
            g_core->stat_change(ctx, owner, slot, delta);
        }
    }
     
    for (int i = 0; i < static_cast<int>(row.db->size()); ++i) {
        const int fixed = (*row.db)[i];
        if (fixed >= 100 && g_core && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, 1 - owner, fixed, DamageKind::FIXED, owner);
            break;
        }
    }
    return EffectResult::kOk;
}

EffectResult soulmark_607_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 607)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 607);
    const int fixed = db_at(row, 1, 150);
    if (fixed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, 1 - owner, fixed, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;    
}

}   

 
SOUL_PROGRAM(607, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_607_round_start)});
SOUL_PROGRAM(612, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_612_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_612_round_start)});
SOUL_PROGRAM(622, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_622_round_start)});
SOUL_PROGRAM(636, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_636_round_start),
                   SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_636_skill_effect),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_636_skill_effect)});
SOUL_PROGRAM(641, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_641_round_start)});
SOUL_PROGRAM(642, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_642_round_start)});
