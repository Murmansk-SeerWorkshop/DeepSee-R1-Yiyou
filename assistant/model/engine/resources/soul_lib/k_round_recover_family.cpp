 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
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

 
bool armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(storage_key);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(storage_key, int{-1}).first;
    }
    int* armed_epoch = std::any_cast<int>(&it->second);
    if (!armed_epoch) {
        return true;
    }
    if (*armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    *armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

bool is_attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 

EffectResult soulmark_637_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 637)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 637);
    const int heal = db_at(row, 0, 150);
    if (heal > 0 && g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, heal);
    }
    return EffectResult::kOk;
}

EffectResult soulmark_637_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 637 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 637);
    const int denom = db_at(row, 1, row.monster_id == 2892 ? 3 : 0);
    if (denom <= 0) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, denom](BattleContext* wctx, const BattleEvent& ev) {
             
            if (!wctx || ev.target != owner || ev.actor < 0 || ev.actor > 1
                || ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 637) || !is_attack_damage_event(ev)) {
                return;
            }
            if (g_core && g_core->deal_pink_damage) {
                g_core->deal_pink_damage(wctx, ev.actor, ev.amount / denom,
                                         DamageKind::FIXED, owner);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 637);
    return EffectResult::kOk;
}

 

EffectResult soulmark_693_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 693)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {
        return EffectResult::kOk;
    }
    const bool is_attribute =
        ctx->getPet(owner).skills[idx].type == SkillType::Attribute;
    const HostRow row = host_row(ctx, args, 693);
    const int attack_fixed_flag = db_at(row, 0, -1);
    const int lost_pct = db_at(row, 1, -1);
    int heal_flag = db_at(row, 2, -1);
    int heal_amount = db_at(row, 3, -1);
     
    if (heal_flag < 0) {
        if (row.monster_id == 2992) {
            heal_flag = 2;
            heal_amount = 200;
        } else if (row.monster_id == 3144) {
            heal_flag = 1;
            heal_amount = 150;
        }
    }
    if (attack_fixed_flag < 0 && heal_flag < 0) {
        return EffectResult::kOk;
    }
    if (!is_attribute) {
        if (attack_fixed_flag == 1 && lost_pct > 0 && g_core && g_core->deal_pink_damage) {
            const ElfPet& self = ctx->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            const int lost = max_hp > 0 ? max_hp - self.hp : 0;
            if (lost > 0) {
                g_core->deal_pink_damage(ctx, ctx->opponent(owner),
                                         lost * lost_pct / 100, DamageKind::FIXED, owner);
            }
        }
        if (heal_flag == 1 && heal_amount > 0 && g_core && g_core->heal_amount) {
            g_core->heal_amount(ctx, owner, heal_amount);
        }
    } else if (heal_flag == 2 && heal_amount > 0 && g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, heal_amount);
    }
    return EffectResult::kOk;
}

 

constexpr int k227CountBase = 990227000;    

EffectResult soulmark_227_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    ctx->getPet(owner).soulmark_storage[k227CountBase] = int{0};
    return EffectResult::kOk;
}

EffectResult soulmark_227_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 227)) {
        return EffectResult::kOk;
    }
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(k227CountBase);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(k227CountBase, int{0}).first;
    }
    int* count = std::any_cast<int>(&it->second);
    if (!count) {
        return EffectResult::kOk;
    }
    ++*count;
    if (*count % 3 == 0) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

 

 
STATE_DISPLAY(21707, "本次出战已消耗首回合保护", "bool")
EffectResult soulmark_217_arm(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 ||
        !ctx->getPet(owner).on_stage_storage.emplace(21707, false).second)
        return EffectResult::kOk;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, 1, false,
        [owner](BattleContext* b, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor != 1-owner ||
                !is_attack_damage_event(ev) || b->getPet(owner).hp > 0) return;
            auto& consumed = b->getPet(owner).on_stage_storage.at(21707);
            if (std::any_cast<bool>(consumed)) return;
            consumed = true;
            b->getPet(owner).hp = 1;
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 217);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(637, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_637_arm,
                    false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_637_round_start)});
SOUL_PROGRAM(693, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_693_skill_effect),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_693_skill_effect)});
SOUL_PROGRAM(227, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_227_enter,
                    false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_227_round_start)});
SOUL_PROGRAM(217, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_217_arm)});
