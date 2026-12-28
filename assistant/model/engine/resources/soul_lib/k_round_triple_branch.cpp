 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <set>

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

 
void reduce_random_slots(BattleContext* ctx, int owner, int target, int slots, int delta) {
    ElfPet& pet = ctx->getPet(target);
    const int n = static_cast<int>(pet.skills.size());
    if (n <= 0 || slots <= 0) {
        return;
    }
    std::set<int> picked;
    while (static_cast<int>(picked.size()) < std::min(slots, n)) {
        picked.insert(choose_soul_range(*ctx, 1896, 0, owner, target, 0, n - 1));
    }
    int slot_idx = 0;
    for (Skills& skill : pet.skills) {
        const int idx = slot_idx++;
        if (picked.count(idx) == 0 || skill.pp == -1) {
            continue;    
        }
        const int before = skill.pp;
        skill.pp = std::max(0, skill.pp - delta);
        if (skill.pp != before) {
            ctx->event_center_.emit(BattleEvent{
                EventType::EVENT_PP_REDUCED,  -1, target,
                 before - skill.pp, static_cast<int>(ctx->currentState),
                 -1,  false,  idx});
        }
    }
}

EffectResult soulmark_1896_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1896)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1896);
    const int pp_slots = db_at(row, 0, 3);
    const int pp_delta = db_at(row, 1, 1);
    const int amp_pct = db_at(row, 2, 0);
    const int base_shield = db_at(row, 3, 0);
    const int base_cover = db_at(row, 4, 200);
    const int extra = db_at(row, 6, 0);
    const int foe = ctx->opponent(owner);
    ElfPet& self = ctx->getPet(owner);
    const int self_max = resolve_pet_max_hp(self);

    if (self_max > 0 && self.hp == self_max) {
         
        if (pp_delta > 0 && g_core && g_core->pp_reduce
            && pp_slots >= static_cast<int>(ctx->getPet(foe).skills.size())) {
            g_core->pp_reduce(ctx, foe, pp_delta);    
        } else if (pp_delta > 0) {
            reduce_random_slots(ctx, owner, foe, pp_slots, pp_delta);
        }
        if (amp_pct > 0) {
            ctx->ws.damage_add_pct[owner] += amp_pct;
        }
        return EffectResult::kOk;
    }
     
    int shield = base_shield;
    int cover = base_cover;
    if (self_max > 0 && self.hp * 2 < self_max) {
        shield += extra;
        cover += extra;
    }
    if (shield > 0) {
        self.shield = std::max(self.shield, shield);
    }
    if (cover > 0) {
        self.cover = std::max(self.cover, cover);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1896, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1896_round_start)});
