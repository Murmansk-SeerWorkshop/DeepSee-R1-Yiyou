 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1562;
constexpr int kWiredKeyBase = 991423000;    
constexpr int kBranchKeyBase = 991424000;   
constexpr int kDmgSumBase = 991425000;      
constexpr int kGateBase = 991426000;        

 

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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 

EffectResult soulmark_1562_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.amount <= 0) {
                return;
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            auto& sum = wctx->plugin_storage[kDmgSumBase + owner];
            sum = any_int_or(sum, 0) + ev.amount;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_1562_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kDmgSumBase + owner] = 0;    
    const HostRow row = host_row(ctx, args, kMark);
    const int shield_denom = db_at(row, 0, -1);
    const int pp_count = db_at(row, 1, -1);
    if (shield_denom <= 0 || pp_count <= 0) {
        return EffectResult::kOk;    
    }
    if (has_any_anomaly(ctx, owner)) {
        const ElfPet& self = ctx->getPet(owner);
        const int max_hp = resolve_pet_max_hp(self);
        if (max_hp > 0 && self.hp > 0) {
            ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority,
                                                max_hp / shield_denom, kMark,  0);
        }
        ctx->plugin_storage[kBranchKeyBase + owner] = 0;
    } else {
        ctx->plugin_storage[kBranchKeyBase + owner] = 1;
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_1562_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int gate_denom = db_at(row, 2, -1);
    const int heal_denom = db_at(row, 3, -1);
    if (gate_denom <= 0 || heal_denom <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
     
    int branch = 0;
    const auto bit = ctx->plugin_storage.find(kBranchKeyBase + owner);
    if (bit != ctx->plugin_storage.end()) {
        branch = any_int_or(bit->second, 0);
        ctx->plugin_storage.erase(bit);
    }
    if (branch == 1 && g_core && g_core->pp_zero_slot) {
        const int opp = 1 - owner;
        const int pp_count = db_at(row, 1, 1);
        int done = 0;
        int guard = 0;
        while (done < pp_count && guard < 100) {
            ++guard;
             
            const int slot = choose_soul_range(*ctx, kMark, 0, owner, opp, 0, 4);
            if (g_core->pp_zero_slot(ctx, opp, slot, owner) ==
                PpReduceResult::SUCCESS) {
                ++done;
            }
        }
    }
     
     
    int dmg_sum = 0;
    const auto dit = ctx->plugin_storage.find(kDmgSumBase + owner);
    if (dit != ctx->plugin_storage.end()) {
        dmg_sum = any_int_or(dit->second, 0);
    }
    const int gate_value = max_hp / gate_denom;
    ctx->plugin_storage[kGateBase + owner] = gate_value;
    if (self.hp > 0 && dmg_sum < gate_value && g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, max_hp / heal_denom);
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(1562, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1562_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1562_round_start,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1562_round_end,
                     false,  false)});
