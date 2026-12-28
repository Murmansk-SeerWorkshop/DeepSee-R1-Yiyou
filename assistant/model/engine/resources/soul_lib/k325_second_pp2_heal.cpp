 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 643;
constexpr int kChanceFallback = 100;   
constexpr int kPpCutFallback = 2;      
constexpr int kHealDenomFallback = 2;  

 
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

 
EffectResult k325_643_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pct = db_at(row, 0, kChanceFallback);       
    const int pp_cut = db_at(row, 1, kPpCutFallback);      
    const int heal_denom = db_at(row, 2, kHealDenomFallback);   
    if (pct <= 0 || pp_cut <= 0 || heal_denom <= 0) {
        return EffectResult::kOk;
    }
     
    const int opp = ctx->opponent(owner);
    if (!roll_soul_percent(*ctx, kMarkId, 0, owner, opp, pct)) {
        return EffectResult::kOk;
    }
     
    ElfPet& foe = ctx->getPet(opp);
    for (Skills& s : foe.skills) {
        s.pp = (s.pp > pp_cut) ? (s.pp - pp_cut) : 0;
    }
     
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp > 0 && self.hp > 0 && self.hp < max_hp) {
        const int lost = max_hp - self.hp;
        const int amount = lost / heal_denom;
        if (amount > 0) {
            (void)g_core->heal_amount(ctx, owner, amount);
        }
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k325_643_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
